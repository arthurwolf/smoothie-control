// Host tests for ContentFiles (plan Task 1.2): the single SD/flash write API and its change events.
#include "sc_platform/content_files.hpp"
#include <sys/stat.h>
#include <unistd.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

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
    char pattern[] = "/tmp/content-filesXXXXXX";
    const char* made = mkdtemp(pattern);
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
    CHECK(temporaries_in(root + "/data/screens/src/cnc") == 0);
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
    layout_helpers();
    if (failures) {
        std::cerr << failures << " content-files check(s) failed\n";
        return 1;
    }
    std::cout << "content-files: all checks passed\n";
    return 0;
}
