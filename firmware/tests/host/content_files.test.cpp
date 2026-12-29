// Host tests for ContentFiles (plan Task 1.2): the single SD/flash write API and its change events.
#include "sc_platform/content_files.hpp"
#include "sc_platform/http_file.hpp"
#include "sc_platform/interface_changes.hpp"
#include "sc_platform/card_settings.hpp"
#include "sc_platform/probe_card_archive.hpp"
#include "sc_platform/probe_preferences.hpp"
#include <mbedtls/sha256.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdlib>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

#ifdef SC_TEST_RENAME_FAILURES
// Apply the specified errno to a single rename call. Zero performs real I/O.
static std::vector<int> rename_errors;
extern "C" int __real_rename(const char*, const char*);
extern "C" int __wrap_rename(const char* from, const char* to) {
    if (!rename_errors.empty()) {
        const auto error = rename_errors.front();
        rename_errors.erase(rename_errors.begin());
        if (error) { errno = error; return -1; }
    }
    return __real_rename(from, to);
}
#endif

using namespace smoothie_control::platform;
namespace {
int failures = 0;
#define CHECK(condition)                                                                  \
    do {                                                                                  \
        if (!(condition)) {                                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #condition "\n"; \
            ++failures;                                                                   \
        }                                                                                 \
    } while (0)

std::string make_root() {
    auto pattern = (std::filesystem::temp_directory_path() / "content-filesXXXXXX").string();
    const char* made = mkdtemp(pattern.data());
    if (!made) std::abort();
    return made;
}
void put(const std::string& path, const std::string& text) {
    std::ofstream(path, std::ios::binary) << text;
}
std::string get(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
bool present(const std::string& path) {
    struct stat st{};
    return ::stat(path.c_str(), &st) == 0;
}
std::vector<uint8_t> bytes(const std::string& text) { return {text.begin(), text.end()}; }
ContentPath sd(std::string relative) { return ContentPath{ContentRoot::sd, std::move(relative)}; }
struct Recorder {
    std::vector<ChangeEvent> events;
    // Snapshot of the target file content at event time, to prove events follow publication.
    std::vector<std::string> seen;
    std::string root;
    void attach(ContentFiles& files) {
        files.subscribe([this](const ChangeEvent& event) {
            events.push_back(event);
            seen.push_back(event.path.relative.empty() ? std::string() : get(root + "/" + event.path.relative));
        });
    }
};
size_t temporaries_in(const std::string& directory) {
    ContentFiles probe(directory, "");
    std::vector<DirectoryEntry> entries;
    if (!probe.list(sd(""), 1000, entries).ok()) return 0;
    size_t count = 0;
    for (const auto& entry : entries)
        if (entry.name.find(".sc-tmp-") != std::string::npos) ++count;
    return count;
}
void make_tree(ContentFiles& files, const std::string& relative) { CHECK(files.make_directories(sd(relative), ChangeOrigin::shell).ok()); }

void write_atomic_emits_one_written_event_after_rename() {
    const auto root = make_root();
    ContentFiles files(root, "");
    make_tree(files, "data/system");
    Recorder recorder{{}, {}, root};
    recorder.attach(files);
    CHECK(files.write_atomic(sd("data/system/config.yaml"), bytes("a: 1\n"), ChangeOrigin::config).ok());
    CHECK(recorder.events.size() == 1);
    if (recorder.events.size() == 1) {
        CHECK(recorder.events[0].kind == ChangeKind::written);
        CHECK(recorder.events[0].origin == ChangeOrigin::config);
        CHECK(recorder.events[0].path == sd("data/system/config.yaml"));
        CHECK(recorder.seen[0] == "a: 1\n");  // listener sees the published content
    }
    CHECK(get(root + "/data/system/config.yaml") == "a: 1\n");
    CHECK(temporaries_in(root + "/data/system") == 0);
    FileStamp stamp;
    CHECK(files.stat(sd("data/system/config.yaml"), stamp).ok() && stamp.size == 5);
    std::vector<uint8_t> back;
    CHECK(files.read(sd("data/system/config.yaml"), 100, back).ok() && back == bytes("a: 1\n"));
    CHECK(files.read(sd("data/system/config.yaml"), 2, back).code == "content_too_large");
    CHECK(files.read_range(sd("data/system/config.yaml"), 2, 10, back).ok() && back == bytes(" 1\n"));
    CHECK(files.read_range(sd("data/system/config.yaml"), 0, 3, back).ok() && back == bytes("a: "));
    CHECK(files.read_range(sd("data/system/config.yaml"), 5, 3, back).ok() && back.empty());
    CHECK(files.read_range(sd("data/system/config.yaml"), 1, 2, back).ok() && back == bytes(": "));
    CHECK(files.read_range(sd("data/system/config.yaml"), UINT64_MAX, 3, back).ok() && back.empty());
}

void scans_are_bounded_and_stop_on_change() {
    const auto root = make_root();
    const std::string source(65537, 'x');
    put(root + "/sample", source);
    unsigned guards = 0;
    ContentFiles files([&](ContentRoot, bool write, const auto& work) {
        CHECK(!write);
        ++guards;
        return work(root);
    }, {});
    FileStamp stamp;
    bool directory = true;
    CHECK(files.inspect(sd("sample"), stamp, directory).ok());
    CHECK(!directory && stamp.size == source.size() && guards == 1);
    std::string result;
    auto consume = [&](const uint8_t* data, size_t count) {
        CHECK(count > 0 && count <= 4096);
        result.append(reinterpret_cast<const char*>(data), count);
    };
    CHECK(files.read_blocks(sd("sample"), stamp, consume).ok());
    CHECK(result == source && guards == 3);
    result.clear();
    put(root + "/sample", "changed");
    CHECK(files.read_blocks(sd("sample"), stamp, consume).code == "content_changed");
    CHECK(result.empty());
    put(root + "/sample", "");
    CHECK(files.stat(sd("sample"), stamp).ok());
    CHECK(files.read_blocks(sd("sample"), stamp, consume).ok());
    CHECK(result.empty());
}

void copy_slices_share_one_guard_and_reject_remounts() {
    const auto root = make_root();
    const std::string source(65537, 'x');
    put(root + "/sample", source);
    unsigned guards = 0;
    bool inside = false;
    ContentFiles files([&](ContentRoot, bool, const auto& work) {
        CHECK(!inside);
        inside = true;
        ++guards;
        auto result = work(root);
        inside = false;
        return result;
    }, {});
    FileStamp stamp;
    CHECK(files.stat(sd("sample"), stamp).ok());
    ContentWriteSession destination;
    CHECK(files.begin_write(sd("copy"), stamp.size, ChangeOrigin::shell, destination).ok());
    guards = 0;
    CHECK(files.copy_slice(sd("sample"), stamp, destination, 65536).ok());
    CHECK(guards == 1 && destination.written() == 65536);
    CHECK(files.copy_slice(sd("sample"), stamp, destination, 4096).ok());
    CHECK(guards == 2 && destination.written() == stamp.size);
    CHECK(destination.commit().ok());
    CHECK(get(root + "/copy") == source);
    CHECK(files.begin_write(sd("copy"), stamp.size, ChangeOrigin::shell, destination).ok());
    CHECK(files.copy_slice(sd("sample"), stamp, destination, 3).ok());
    files.notify_volume_reset(ContentRoot::sd);
    CHECK(files.copy_slice(sd("sample"), stamp, destination, 4096).code == "content_volume_changed");
    CHECK(!destination.commit().ok());
    CHECK(get(root + "/copy") == source && files.open_sessions() == 0);
}

void listing_visits_only_the_requested_window() {
    const auto root = make_root();
    ContentFiles files(root, "");
    for (const auto* name : {"c", "a", "b"}) put(root + "/" + name, name);
    std::string seen;
    auto first = [&](const StampedDirectoryEntry& entry) {
        CHECK(!entry.is_directory && entry.stamp.size == 1);
        seen += entry.name;
        return false;
    };
    size_t total = 0;
    CHECK(files.visit_page(sd(""), 3, 1, total, first).ok());
    CHECK(total == 3 && seen == "b");
    CHECK(files.visit_page(sd(""), 3, 3, total, first).ok());
    CHECK(total == 3 && seen == "b");
    CHECK(files.visit_page(sd(""), 2, 0, total, first).code == "content_too_large");
    CHECK(seen == "b");
}

void web_download_is_bounded_and_stops_on_replacement() {
    using http_file::Download;
    const auto root = make_root();
    unsigned guards = 0;
    ContentFiles files([&](ContentRoot, bool write, const auto& work) {
        CHECK(!write);
        ++guards;
        return work(root);
    }, {});
    std::string source(Download::block_size, 'a');
    source += "xyz";
    put(root + "/source", source);
    Download stream("/source");
    CHECK(!stream.range(0, 1));
    CHECK(stream.service(files) && stream.size() == source.size());
    CHECK(!stream.range(0, 0) && !stream.range(0, Download::block_size + 1));
    CHECK(!stream.range(UINT64_MAX, 1) && !stream.range(source.size(), 1));
    CHECK(stream.range(0, Download::block_size) && stream.service(files));
    CHECK(guards == 2);  // first stat and a single protected range read
    CHECK(stream.data() == bytes(source.substr(0, Download::block_size)));
    const auto* block = stream.data().data();
    CHECK(stream.range(Download::block_size, 3) && stream.service(files));
    CHECK(stream.data() == bytes("xyz") && stream.data().data() == block);
    CHECK(stream.range(Download::block_size - 1, 3) && stream.service(files));
    CHECK(stream.data() == bytes("axy") && guards == 4);
    CHECK(!stream.service(files) && stream.data().empty() && guards == 4);
    FileStamp stale;
    CHECK(files.stat(sd("source"), stale).ok());
    stale.mtime ^= 1;
    auto stale_bytes = bytes("previous");
    CHECK(files.read_range_if(sd("source"), 0, 3, stale_bytes, &stale).code == "content_changed");
    CHECK(stale_bytes.empty());
    CHECK(stream.range(0, 1));
    put(root + "/source", "different");
    CHECK(!stream.service(files) && stream.data().empty());
    Download remount("/source");
    CHECK(remount.service(files) && remount.range(0, 3));
    files.notify_volume_reset(ContentRoot::sd);
    CHECK(!remount.service(files) && remount.data().empty());
    put(root + "/empty", "");
    Download empty("/empty");
    CHECK(empty.service(files) && empty.size() == 0 && !empty.range(0, 1));
    for (const char* path : {"/", "/missing", "relative", "/../source", "/bad path"}) {
        Download invalid(path);
        CHECK(!invalid.service(files) && invalid.missing());
    }
}

#ifdef SC_TEST_RENAME_FAILURES
void failed_rename_preserves_previous_content() {
    const auto root = make_root();
    ContentFiles files(root, "");
    put(root + "/original", "first");
    auto replace = [&] { return files.write_atomic(sd("original"), bytes("second"), ChangeOrigin::shell); };
    rename_errors = {EIO};
    CHECK(!replace().ok() && get(root + "/original") == "first");
    rename_errors = {EEXIST, 0, EIO};
    CHECK(!replace().ok() && get(root + "/original") == "first");
    CHECK(!present(root + "/.original.sc-prev"));
    rename_errors = {EEXIST};
    CHECK(replace().ok() && get(root + "/original") == "second");
    CHECK(!present(root + "/.original.sc-prev"));
    rename_errors = {EEXIST, 0, EIO, EIO};
    CHECK(replace().code == "content_restore_failed");
    CHECK(get(root + "/.original.sc-prev") == "second");
    put(root + "/original", "third");
    rename_errors = {EEXIST};
    CHECK(replace().code == "content_recovery_pending");
    CHECK(get(root + "/original") == "third" && get(root + "/.original.sc-prev") == "second");
    CHECK(rename_errors.empty() && files.open_sessions() == 0);
}
#endif

void temporary_names_require_exact_spelling_and_exclusive_creation() {
    using namespace content_layout;
    CHECK(temporary_name(".a.sc-tmp-1") && temporary_name(".a.b.sc-tmp-4294967295"));
    for (const char* name : {"a.sc-tmp-1", ".sc-tmp-3", ".a.sc-tmp-", ".a.sc-tmp-0", ".a.sc-tmp-01",
                             ".a.sc-tmp-4294967296", ".a.sc-tmp-1.txt", "a.sc-tmp-user"})
        CHECK(!temporary_name(name));
    CHECK(replaced_folder(".trash-a-b-999").value_or("") == "a-b");
    for (const char* name : {".trash-user", ".trash-a-0", ".trash-A-1", ".trash-a-1000", ".trash-a-2.bak"})
        CHECK(!replaced_folder(name));
    const auto root = make_root();
    ContentFiles files(root, "");
    put(root + "/.a.sc-tmp-1", "other");
    ContentWriteSession session;
    CHECK(files.begin_write(sd("a"), 1, ChangeOrigin::shell, session).ok());
    CHECK(files.remove(sd(".a.sc-tmp-2"), ChangeOrigin::sweeper).code == "content_busy");
    CHECK(session.append(reinterpret_cast<const uint8_t*>("x"), 1).ok());
    CHECK(session.commit().ok());
    CHECK(get(root + "/a") == "x" && get(root + "/.a.sc-tmp-1") == "other");
}

void interrupted_session_publishes_nothing() {
    const auto root = make_root();
    ContentFiles files(root, "");
    make_tree(files, "data/screens/src/cnc");
    put(root + "/data/screens/src/cnc/home.yaml", "old");
    Recorder recorder{{}, {}, root};
    recorder.attach(files);
    {
        ContentWriteSession session;
        CHECK(files.begin_write(sd("data/screens/src/cnc/home.yaml"), 3, ChangeOrigin::mtp, session).ok());
        CHECK(files.open_sessions() == 1);
        CHECK(session.append(reinterpret_cast<const uint8_t*>("ne"), 2).ok());
        // destroyed without commit
    }
    CHECK(files.open_sessions() == 0);
    CHECK(recorder.events.empty());
    CHECK(get(root + "/data/screens/src/cnc/home.yaml") == "old");
    CHECK(temporaries_in(root + "/data/screens/src/cnc") == 0);
    // A short commit is rejected and also publishes nothing.
    ContentWriteSession session;
    CHECK(files.begin_write(sd("data/screens/src/cnc/home.yaml"), 3, ChangeOrigin::mtp, session).ok());
    CHECK(session.append(reinterpret_cast<const uint8_t*>("ne"), 2).ok());
    CHECK(session.commit().code == "content_size_mismatch");
    CHECK(get(root + "/data/screens/src/cnc/home.yaml") == "old");
    CHECK(recorder.events.empty());
    CHECK(files.open_sessions() == 0);
    // Overrun is rejected at append.
    CHECK(files.begin_write(sd("data/screens/src/cnc/home.yaml"), 1, ChangeOrigin::mtp, session).ok());
    CHECK(session.append(reinterpret_cast<const uint8_t*>("ne"), 2).code == "content_size_mismatch");
    session.abort();
    CHECK(temporaries_in(root + "/data/screens/src/cnc") == 0);
}

void failed_write_emits_no_event() {
    const auto root = make_root();
    ContentFiles files(root, "");
    Recorder recorder{{}, {}, root};
    recorder.attach(files);
    // Parent directory missing.
    CHECK(files.write_atomic(sd("missing/dir/file.yaml"), bytes("x"), ChangeOrigin::web).code == "content_not_found");
    // Target is a directory.
    make_tree(files, "data/x");
    recorder.events.clear();
    CHECK(files.write_atomic(sd("data/x"), bytes("x"), ChangeOrigin::web).code == "content_is_directory");
    CHECK(recorder.events.empty());
    // No flash root configured.
    CHECK(files.write_atomic(ContentPath{ContentRoot::flash, "a"}, bytes("x"), ChangeOrigin::web).code == "content_root_unavailable");
    CHECK(recorder.events.empty());
}

void rename_emits_from_and_to() {
    const auto root = make_root();
    ContentFiles files(root, "");
    make_tree(files, "data/system");
    put(root + "/data/system/a.yaml", "A");
    Recorder recorder{{}, {}, root};
    recorder.attach(files);
    CHECK(files.rename(sd("data/system/a.yaml"), sd("data/system/b.yaml"), ChangeOrigin::shell).ok());
    CHECK(recorder.events.size() == 2);
    if (recorder.events.size() == 2) {
        CHECK(recorder.events[0].kind == ChangeKind::renamed_from && recorder.events[0].path == sd("data/system/a.yaml"));
        CHECK(recorder.events[1].kind == ChangeKind::renamed_to && recorder.events[1].path == sd("data/system/b.yaml"));
    }
    CHECK(!present(root + "/data/system/a.yaml") && get(root + "/data/system/b.yaml") == "A");
    // Replacing an existing file is allowed; replacing a directory is not.
    put(root + "/data/system/c.yaml", "C");
    CHECK(files.rename(sd("data/system/c.yaml"), sd("data/system/b.yaml"), ChangeOrigin::shell).ok());
    CHECK(get(root + "/data/system/b.yaml") == "C");
    make_tree(files, "data/system/d");
    CHECK(files.rename(sd("data/system/b.yaml"), sd("data/system/d"), ChangeOrigin::shell).code == "content_exists");
    CHECK(files.rename(sd("data/system/b.yaml"), ContentPath{ContentRoot::flash, "b"}, ChangeOrigin::shell).code == "content_cross_root");
}

void remove_tree_emits_directory_removed_once() {
    const auto root = make_root();
    ContentFiles files(root, "");
    make_tree(files, "data/tree/a/b");
    put(root + "/data/tree/a/b/1.yaml", "1");
    put(root + "/data/tree/a/2.yaml", "2");
    Recorder recorder{{}, {}, root};
    recorder.attach(files);
    const Operation operation(OperationId{1, 1}, UINT64_MAX);
    CHECK(files.remove_tree(sd("data/tree"), ChangeOrigin::shell, operation).ok());
    CHECK(recorder.events.size() == 1);
    if (!recorder.events.empty()) CHECK(recorder.events[0].kind == ChangeKind::directory_removed && recorder.events[0].path == sd("data/tree"));
    CHECK(!present(root + "/data/tree"));
    // remove() of a non-empty directory fails without events.
    make_tree(files, "data/full");
    put(root + "/data/full/x", "x");
    recorder.events.clear();
    CHECK(!files.remove(sd("data/full"), ChangeOrigin::shell).ok());
    CHECK(recorder.events.empty());
    CHECK(files.remove(sd("data/full/x"), ChangeOrigin::shell).ok());
    CHECK(recorder.events.size() == 1 && recorder.events[0].kind == ChangeKind::removed);
    // A cancelled operation stops early but still reports the directory conservatively.
    make_tree(files, "data/cancel/a");
    put(root + "/data/cancel/a/x", "x");
    recorder.events.clear();
    Operation cancelled(OperationId{1, 2}, UINT64_MAX);
    cancelled.cancel();
    CHECK(files.remove_tree(sd("data/cancel"), ChangeOrigin::shell, cancelled).code == "operation_cancelled");
    CHECK(recorder.events.size() == 1 && recorder.events[0].kind == ChangeKind::directory_removed);
}

void volume_reset_bumps_generation() {
    const auto root = make_root();
    ContentFiles files(root, "");
    Recorder recorder{{}, {}, root};
    recorder.attach(files);
    const auto before = files.generation(ContentRoot::sd);
    files.notify_volume_reset(ContentRoot::sd);
    CHECK(files.generation(ContentRoot::sd) == before + 1);
    CHECK(files.generation(ContentRoot::flash) == 0);
    CHECK(recorder.events.size() == 1 && recorder.events[0].kind == ChangeKind::volume_reset && recorder.events[0].generation == before + 1);
    uint32_t serial = 0;
    files.set_test_volume_serial(0xABCD1234u);
    CHECK(files.volume_serial(ContentRoot::sd, serial).ok() && serial == 0xABCD1234u);
    CHECK(!files.volume_serial(ContentRoot::builtin, serial).ok());
    // Unsubscribed listeners no longer receive events.
    ContentFiles::ListenerId id = files.subscribe([](const ChangeEvent&) { std::abort(); });
    files.unsubscribe(id);
    files.notify_volume_reset(ContentRoot::sd);
}

void rejects_parent_escape() {
    const auto root = make_root();
    ContentFiles files(root, "");
    for (const char* bad : {"../x", "a/../b", "/abs", "a//b", "./a", "a/.", "", "a\\b", "a/", "a/\x01"}) {
        CHECK(check_content_relative(bad).code == "content_path_invalid");
        CHECK(files.write_atomic(sd(bad), bytes("x"), ChangeOrigin::web).code == "content_path_invalid");
    }
    CHECK(check_content_relative("data/screens/src/a b/c.yaml").ok());
    CHECK(check_content_relative(std::string(513, 'a')).code == "content_path_invalid");
}

void builtin_root_is_read_only() {
    const auto root = make_root();
    ContentFiles files(root, "");
    const ContentPath builtin{ContentRoot::builtin, "data/screens/src/x.yaml"};
    CHECK(files.write_atomic(builtin, bytes("x"), ChangeOrigin::web).code == "content_read_only");
    CHECK(files.remove(builtin, ChangeOrigin::web).code == "content_read_only");
    CHECK(files.make_directories(builtin, ChangeOrigin::web).code == "content_read_only");
    std::vector<uint8_t> out;
    CHECK(!files.read(builtin, 10, out).ok());
}

void source_write_removes_packs_before_publish() {
    const auto root = make_root();
    ContentFiles files(root, "");
    make_tree(files, "data/screens/src/cnc");
    make_tree(files, "data/screens/compiled/round-360/cnc");
    make_tree(files, "data/screens/compiled/rect-800x480/cnc");
    put(root + "/data/screens/src/cnc/home.yaml", "v1");
    put(root + "/data/screens/compiled/round-360/cnc/home.scpk", "P1");
    put(root + "/data/screens/compiled/rect-800x480/cnc/home.scpk", "P2");
    put(root + "/data/screens/compiled/round-360/cnc/other.scpk", "keep");
    // Injected failure after pack removal: the source keeps v1 and the packs are already gone,
    // which is the safe state (missing pack = compile again), never new source + old pack.
    files.set_test_fault(ContentFiles::TestFault::fail_after_pack_removal);
    CHECK(files.write_atomic(sd("data/screens/src/cnc/home.yaml"), bytes("v2"), ChangeOrigin::editor).code == "content_test_fault");
    CHECK(get(root + "/data/screens/src/cnc/home.yaml") == "v1");
    CHECK(!present(root + "/data/screens/compiled/round-360/cnc/home.scpk"));
    CHECK(!present(root + "/data/screens/compiled/rect-800x480/cnc/home.scpk"));
    CHECK(get(root + "/data/screens/compiled/round-360/cnc/other.scpk") == "keep");
    CHECK(temporaries_in(root + "/data/screens/src/cnc") == 0);
    files.set_test_fault(ContentFiles::TestFault::none);
    // Normal write: removed events for each pack precede the written event.
    put(root + "/data/screens/compiled/round-360/cnc/home.scpk", "P1");
    Recorder recorder{{}, {}, root};
    recorder.attach(files);
    CHECK(files.write_atomic(sd("data/screens/src/cnc/home.yaml"), bytes("v2"), ChangeOrigin::editor).ok());
    CHECK(recorder.events.size() == 2);
    if (recorder.events.size() == 2) {
        CHECK(recorder.events[0].kind == ChangeKind::removed && recorder.events[0].path == sd("data/screens/compiled/round-360/cnc/home.scpk"));
        CHECK(recorder.events[1].kind == ChangeKind::written && recorder.events[1].path == sd("data/screens/src/cnc/home.yaml"));
    }
    // A .yml source maps to the same pack name.
    put(root + "/data/screens/compiled/round-360/cnc/alt.scpk", "P");
    put(root + "/data/screens/src/cnc/alt.yml", "a");
    CHECK(files.remove(sd("data/screens/src/cnc/alt.yml"), ChangeOrigin::mtp).ok());
    CHECK(!present(root + "/data/screens/compiled/round-360/cnc/alt.scpk"));
    // Writes outside src/ never touch packs.
    make_tree(files, "data/system");
    CHECK(files.write_atomic(sd("data/system/home.yaml"), bytes("x"), ChangeOrigin::config).ok());
    CHECK(get(root + "/data/screens/compiled/round-360/cnc/other.scpk") == "keep");
}

void rename_of_source_directory_removes_pack_directories() {
    const auto root = make_root();
    ContentFiles files(root, "");
    make_tree(files, "data/screens/src/cnc");
    make_tree(files, "data/screens/compiled/round-360/cnc");
    make_tree(files, "data/screens/compiled/round-360/laser");
    put(root + "/data/screens/src/cnc/home.yaml", "v1");
    put(root + "/data/screens/compiled/round-360/cnc/home.scpk", "P");
    put(root + "/data/screens/compiled/round-360/laser/home.scpk", "stale");
    Recorder recorder{{}, {}, root};
    recorder.attach(files);
    CHECK(files.rename(sd("data/screens/src/cnc"), sd("data/screens/src/laser"), ChangeOrigin::mtp).ok());
    CHECK(!present(root + "/data/screens/compiled/round-360/cnc"));
    CHECK(!present(root + "/data/screens/compiled/round-360/laser"));  // destination packs are stale too
    CHECK(get(root + "/data/screens/src/laser/home.yaml") == "v1");
    size_t directory_removed = 0;
    for (const auto& event : recorder.events) directory_removed += event.kind == ChangeKind::directory_removed;
    CHECK(directory_removed == 2);
    CHECK(recorder.events.size() == 4 && recorder.events[2].kind == ChangeKind::renamed_from && recorder.events[3].kind == ChangeKind::renamed_to);
    // Listing is sorted and bounded.
    std::vector<DirectoryEntry> entries;
    CHECK(files.list(sd("data/screens/src"), 10, entries).ok() && entries.size() == 1 && entries[0].name == "laser" && entries[0].is_directory);
    put(root + "/data/screens/src/b", "");
    put(root + "/data/screens/src/a", "");
    CHECK(files.list(sd("data/screens/src"), 10, entries).ok() && entries.size() == 3 && entries[0].name == "a");
    CHECK(files.list(sd("data/screens/src"), 2, entries).code == "content_too_large");
}

void conditional_write_checks_source_and_dependencies() {
    const auto root = make_root();
    ContentFiles files(root, "");
    make_tree(files, "data/screens/src/cnc");
    make_tree(files, "data/screens/compiled/round-360/cnc");
    const auto source = sd("data/screens/src/cnc/home.yaml");
    const auto dependency = sd("data/screens/src/cnc/theme.yaml");
    const auto pack = root + "/data/screens/compiled/round-360/cnc/home.scpk";
    const auto original = bytes("original");
    const auto theme = bytes("theme-original");
    const auto next = bytes("candidate");
    CHECK(files.write_atomic(source, original, ChangeOrigin::editor).ok());
    CHECK(files.write_atomic(dependency, bytes("theme-modified"), ChangeOrigin::editor).ok());
    put(pack, "pack");
    const std::vector<ContentWriteExpectation> expected{{source, &original}, {dependency, &theme}};
    CHECK(files.write_atomic_if(source, next, ChangeOrigin::llm, expected).code == "edit_conflict");
    CHECK(get(root + "/" + source.relative) == "original");
    CHECK(present(pack));
    CHECK(files.write_atomic(dependency, theme, ChangeOrigin::editor).ok());
    CHECK(files.write_atomic_if(source, next, ChangeOrigin::llm, expected).ok());
    CHECK(get(root + "/" + source.relative) == "candidate");
    CHECK(!present(pack));
    CHECK(files.write_atomic_if(source, bytes("competing"), ChangeOrigin::llm, expected).code == "edit_conflict");
    const auto override_path = sd("data/screens/src/cnc/home.override");
    const std::vector<ContentWriteExpectation> absent{{source, &next}, {override_path, nullptr}};
    CHECK(files.write_atomic_if(override_path, next, ChangeOrigin::llm, absent).ok());
    CHECK(files.write_atomic_if(override_path, original, ChangeOrigin::llm, absent).code == "edit_conflict");
    const auto journal = bytes("oldcandidate");
    CHECK(files.write_atomic_if(source, journal.data(), 3, ChangeOrigin::llm, {{source, &journal, 4}}).code == "edit_conflict");
    CHECK(files.write_atomic_if(source, journal.data(), 3, ChangeOrigin::llm,
                                {{source, &journal, SIZE_MAX}}).code == "edit_conflict");
    CHECK(files.write_atomic_if(source, journal.data(), 3, ChangeOrigin::llm, {{source, &journal, 3}}).ok());
    CHECK(get(root + "/" + source.relative) == "old");
    const auto empty = bytes("");
    CHECK(files.write_atomic_if(source, empty, ChangeOrigin::llm, {{source, nullptr}}).code == "edit_conflict");
    CHECK(files.write_atomic(source, empty, ChangeOrigin::editor).ok());
    CHECK(files.write_atomic_if(source, next, ChangeOrigin::llm, {{source, &journal, journal.size()}}).ok());
    CHECK(temporaries_in(root + "/data/screens/src/cnc") == 0);
}

void streamed_publication_checks_same_size_edits_and_card_changes() {
    const auto root = make_root();
    ContentFiles files(root, "");
    const auto source = sd("source.yaml");
    const auto pack = sd("result.scpk");
    auto content = bytes(std::string(8193, 'a'));
    CHECK(files.write_atomic(source, content, ChangeOrigin::editor).ok());
    ContentDigest expected{files.generation(ContentRoot::sd), content.size(), {}};
    CHECK(mbedtls_sha256(content.data(), content.size(), expected.sha256.data(), 0) == 0);
    const std::vector<ContentWriteExpectation> guard{{source, nullptr, 0, expected}};
    CHECK(files.write_atomic_if(pack, bytes("first"), ChangeOrigin::compiler, guard).ok());
    content.back() = 'b';
    CHECK(files.write_atomic(source, content, ChangeOrigin::editor).ok());
    CHECK(files.write_atomic_if(pack, bytes("second"), ChangeOrigin::compiler, guard).code == "edit_conflict");
    content.back() = 'a';
    CHECK(files.write_atomic(source, content, ChangeOrigin::editor).ok());
    CHECK(files.write_atomic_if(pack, bytes("third"), ChangeOrigin::compiler,
                                {{source, &content, 0, expected}}).code == "edit_conflict");
    files.notify_volume_reset(ContentRoot::sd);
    CHECK(files.write_atomic_if(pack, bytes("fourth"), ChangeOrigin::compiler, guard).code == "content_volume_changed");
    CHECK(get(root + "/result.scpk") == "first");
    CHECK(temporaries_in(root) == 0);
}

void preferences_follow_the_original_tool() {
    ProbePreferences prefs;
    CHECK(!prefs.next(1));
    prefs.select("mill/tool1");
    auto first=prefs.next(1);
    CHECK(first&&first==prefs.selected());
    if(!first)return;
    first->loaded=true;
    first->due=601;
    first->values["p_z_plate"]=smoothie_control::JsonValue::Object{{"reads",3}};
    prefs.select("mill/tool2");
    auto second=prefs.next(600);
    CHECK(second&&second!=first&&second->values.empty());
    if(!second)return;
    second->loaded=true;
    CHECK(!prefs.next(600));
    CHECK(prefs.next(601)==first);
    first->busy=true;first->due=0;
    prefs.select("mill/tool1");
    CHECK(prefs.selected()==first&&!prefs.next(602));
    first->busy=false;first->retry=true;
    prefs.select("");
    CHECK(!prefs.next(603));
    for(unsigned i=0;i<7;i++){
        prefs.select("pending"+std::to_string(i));
        CHECK(prefs.accepts_edit());
        prefs.selected()->loaded=true;prefs.selected()->retry=true;
    }
    prefs.select("overflow");
    CHECK(!prefs.accepts_edit());
    prefs.select("mill/tool1");
    CHECK(prefs.accepts_edit()&&prefs.selected()==first&&first->values.count("p_z_plate")==1);
    first->retry=false;first->due=604;
    CHECK(prefs.next(604)==first);
}

void history_preserves_foreign_or_damaged_files() {
    const auto root=make_root();
    ContentFiles files(root,"");
    const std::string owner(64,'a');
    const auto path=root+"/probe-"+owner.substr(0,24)+".bin";
    auto digest=[](const uint8_t* data,size_t n){
        uint8_t hash[32]{};
        CHECK(mbedtls_sha256(data,n,hash,0)==0);
        std::string result;
        for(auto byte:hash){
            result+="0123456789abcdef"[byte>>4];
            result+="0123456789abcdef"[byte&15];
        }
        return result;
    };
    ProbeCardArchive first,second,collision,corrupt;
    ProbeCardArchive::Rows rows{{"hole_centre","mill",1,1,1,1,2,1,1,44,"Measured",4.,5.}};
    CHECK(first.update(files,owner,{},digest).ok&&!present(path));
    CHECK(first.update(files,owner,rows,digest).ok);
    auto restored=second.update(files,owner,{},digest);
    CHECK(restored.ok&&restored.value==smoothie_control::probe_archive::projection(rows));
    const auto saved=get(path);
    CHECK(!collision.update(files,owner.substr(0,63)+"b",rows,digest).ok&&get(path)==saved);
    CHECK(!first.update(files,owner.substr(0,63)+"b",rows,digest).ok&&get(path)==saved);
    CHECK(!first.update(files,"../other",rows,digest).ok&&get(path)==saved);
    rows.front().report="Offsets verified";
    CHECK(second.update(files,owner,rows,digest).ok);
    auto changed=get(path);
    CHECK(changed!=saved&&!first.update(files,owner,rows,digest).ok&&get(path)==changed);
    if(changed.empty())return;
    changed.back()^=1;
    put(path,changed);
    CHECK(!corrupt.update(files,owner,rows,digest).ok&&get(path)==changed);
    files.notify_volume_reset(ContentRoot::sd);
    CHECK(!second.update(files,owner,rows,digest).ok&&get(path)==changed);
}

void card_saves_retry_only_the_document_they_loaded() {
    const auto root = make_root();
    ContentFiles files(root, "");
    CardSettings card;
    Recorder recorder;
    recorder.root = root;
    recorder.attach(files);
    CHECK(card.save(files, "display.brightness: 75").ok());
    CHECK(card.save(files, "display.brightness: 75").ok());
    CHECK(recorder.events.size() == 1);  // An unchanged save emits no write.
    CHECK(card.save(files, std::string(SettingsStore::max_file_bytes + 1, 'x')).code == "content_too_large");
    CHECK(card.save(files, "display.brightness: 76").ok());
    put(root + "/config.yaml", "display.brightness: 77");
    const auto conflict = card.save(files, "display.brightness: 78");
    CHECK(conflict.code == "edit_conflict" && !CardSettings::retryable(conflict));
    CHECK(card.save(files, "display.brightness: 76").code == "edit_conflict");
    CHECK(get(root + "/config.yaml") == "display.brightness: 77");
    CHECK(recorder.events.size() == 2);
    files.notify_volume_reset(ContentRoot::sd);
    CHECK(card.save(files, "display.brightness: 80").code == "content_volume_changed");
    CHECK(CardSettings::retryable(Status::failure("content_io_error", "temporary")));
    CHECK(temporaries_in(root) == 0);

    const auto fallback_root = make_root();
    ContentFiles other(fallback_root, "");
    put(fallback_root + "/config.yaml.tmp", "saved");
    CardSettings recovery;
    CHECK(recovery.save(other, "new").code == "edit_conflict");
    recovery.remember(bytes("saved"), true, other.generation(ContentRoot::sd));
    put(fallback_root + "/config.yaml.tmp", "later");
    CHECK(recovery.save(other, "new").code == "edit_conflict");
    CHECK(!present(fallback_root + "/config.yaml"));
    recovery.remember(bytes("later"), true, other.generation(ContentRoot::sd));
    CHECK(recovery.save(other, "new").ok());
    CHECK(get(fallback_root + "/config.yaml") == "new");
    CHECK(get(fallback_root + "/config.yaml.tmp") == "later");
}

void active_interface_revisions_track_shared_edits_and_swaps() {
    InterfaceChanges changes;
    changes.select(ContentRoot::sd, "laser");
    const auto image = changes.assets();
    const auto screen = changes.destinations();
    changes.note({sd("jobs/example.gcode")});
    changes.note({sd("data/screens/compiled/round-360/laser/home.scpk")});
    changes.note({sd("data/screens/src/laser2/other.png")});
    changes.note({{ContentRoot::flash, "data/screens/src/laser/home.yaml"}});
    CHECK(changes.assets() == image && changes.destinations() == screen);
    changes.note({sd("DATA/SCREENS/SRC/LASER/home.YML")});
    CHECK(changes.assets() == image && changes.destinations() == screen + 1);
    changes.note({sd("data/screens/src/shared/icons/fan.png"), ChangeKind::removed});
    CHECK(changes.assets() == image + 1 && changes.destinations() == screen + 1);
    changes.note({sd("data/screens/src/laser"), ChangeKind::renamed_from});
    CHECK(changes.assets() == image + 2 && changes.destinations() == screen + 2);
    changes.note({sd(""), ChangeKind::volume_reset});
    CHECK(changes.assets() == image + 3 && changes.destinations() == screen + 3);
    changes.select(ContentRoot::builtin, "demo");
    changes.note({sd("data"), ChangeKind::directory_removed});
    CHECK(changes.assets() == image + 4 && changes.destinations() == screen + 4);
}

void layout_helpers() {
    using namespace content_layout;
    CHECK(pack_relative("round-360", "cnc/home.yaml") == "data/screens/compiled/round-360/cnc/home.scpk");
    CHECK(pack_relative("round-360", "cnc/home.yml") == "data/screens/compiled/round-360/cnc/home.scpk");
    CHECK(pack_relative("round-360", "cnc") == "data/screens/compiled/round-360/cnc");
    CHECK(source_relative("data/screens/src/cnc/a.yaml").value_or("") == "cnc/a.yaml");
    CHECK(!source_relative("data/screens/src/").has_value());
    CHECK(!source_relative("data/system/a.yaml").has_value());
    CHECK(source_stem_for_pack("data/screens/compiled/round-360/cnc/home.scpk").value_or("") == "cnc/home");
    CHECK(!source_stem_for_pack("data/screens/compiled/round-360").has_value());
}
} // namespace

int main() {
    write_atomic_emits_one_written_event_after_rename();
    scans_are_bounded_and_stop_on_change();
    copy_slices_share_one_guard_and_reject_remounts();
    listing_visits_only_the_requested_window();
    web_download_is_bounded_and_stops_on_replacement();
#ifdef SC_TEST_RENAME_FAILURES
    failed_rename_preserves_previous_content();
#endif
    temporary_names_require_exact_spelling_and_exclusive_creation();
    interrupted_session_publishes_nothing();
    failed_write_emits_no_event();
    rename_emits_from_and_to();
    remove_tree_emits_directory_removed_once();
    volume_reset_bumps_generation();
    rejects_parent_escape();
    builtin_root_is_read_only();
    source_write_removes_packs_before_publish();
    rename_of_source_directory_removes_pack_directories();
    conditional_write_checks_source_and_dependencies();
    streamed_publication_checks_same_size_edits_and_card_changes();
    preferences_follow_the_original_tool();
    history_preserves_foreign_or_damaged_files();
    card_saves_retry_only_the_document_they_loaded();
    active_interface_revisions_track_shared_edits_and_swaps();
    layout_helpers();
    if (failures) {
        std::cerr << failures << " content-files check(s) failed\n";
        return 1;
    }
    std::cout << "content-files: all checks passed\n";
    return 0;
}
