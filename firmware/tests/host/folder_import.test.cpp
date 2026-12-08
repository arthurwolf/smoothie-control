// Host tests for FolderImport and the serial sd-import session (plan Task 1.7): interfaces are
// uploaded as plain folders and replace data/screens/src/<folder> only at publish.
#include "sc_platform/content_update.hpp"
#include "sc_platform/import_transfer_session.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace smoothie_control::platform;
namespace fs = std::filesystem;
namespace {
int failures = 0;
#define CHECK(condition)                                                                  \
    do {                                                                                  \
        if (!(condition)) {                                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #condition "\n"; \
            ++failures;                                                                   \
        }                                                                                 \
    } while (0)

fs::path make_root() {
    auto pattern = (fs::temp_directory_path() / "folder-importXXXXXX").string();
    const char* made = mkdtemp(pattern.data());
    if (!made) std::abort();
    return made;
}
void put(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}
std::string get(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream out;
    out << in.rdbuf();
    return out.str();
}
const std::string kPackage = "schema_version: \"0.1\"\npackage_id: p\npackage_version: \"1\"\nentry_screen: home.yaml\n";
std::string interface_yaml(const std::string& folder) {
    return "schema_version: \"0.1\"\nid: " + folder + "\ntitle: T\ndescription: D\n";
}
struct Upload { std::string path, bytes; };
std::vector<Upload> interface_files(const std::string& folder, const std::string& home) {
    return {{"package.yaml", kPackage}, {"interface.yaml", interface_yaml(folder)}, {"screens/home.yaml", home}};
}
uint64_t total(const std::vector<Upload>& files) {
    uint64_t sum = 0;
    for (const auto& f : files) sum += f.bytes.size();
    return sum;
}
Status write_all(FolderImport& import, const std::vector<Upload>& files) {
    for (const auto& f : files) {
        // Two chunks per file exercise contiguous offsets.
        const size_t half = f.bytes.size() / 2;
        auto status = import.write(f.path, 0, reinterpret_cast<const uint8_t*>(f.bytes.data()), half, false);
        if (!status.ok()) return status;
        status = import.write(f.path, half, reinterpret_cast<const uint8_t*>(f.bytes.data()) + half, f.bytes.size() - half, true);
        if (!status.ok()) return status;
    }
    return {};
}
Operation op() { return Operation({1, 1}, UINT64_MAX); }

void publish_creates_new_folder() {
    const auto sd = make_root();
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    const auto upload = interface_files("cnc", "id: home\n");
    CHECK(import.begin(ContentRoot::sd, "cnc", total(upload)).ok());
    CHECK(fs::is_directory(sd / "data/screens/src/.incoming-cnc"));
    CHECK(write_all(import, upload).ok());
    auto operation = op();
    CHECK(import.publish(operation).ok());
    CHECK(!import.active());
    CHECK(get(sd / "data/screens/src/cnc/screens/home.yaml") == "id: home\n");
    CHECK(!fs::exists(sd / "data/screens/src/.incoming-cnc"));
    fs::remove_all(sd);
}
void publish_replaces_existing_folder_via_trash() {
    const auto sd = make_root();
    put(sd / "data/screens/src/cnc/package.yaml", kPackage);
    put(sd / "data/screens/src/cnc/interface.yaml", interface_yaml("cnc"));
    put(sd / "data/screens/src/cnc/old-only.yaml", "id: old\n");
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    const auto upload = interface_files("cnc", "id: new\n");
    CHECK(import.begin(ContentRoot::sd, "cnc", total(upload)).ok());
    CHECK(write_all(import, upload).ok());
    // Until publish the existing folder is untouched.
    CHECK(fs::exists(sd / "data/screens/src/cnc/old-only.yaml"));
    auto operation = op();
    CHECK(import.publish(operation).ok());
    CHECK(get(sd / "data/screens/src/cnc/screens/home.yaml") == "id: new\n");
    CHECK(!fs::exists(sd / "data/screens/src/cnc/old-only.yaml"));
    for (const auto& entry : fs::directory_iterator(sd / "data/screens/src"))
        CHECK(entry.path().filename().string().rfind(".", 0) != 0);  // no .trash or .incoming left
    fs::remove_all(sd);
}
void abort_leaves_existing_folder_untouched() {
    const auto sd = make_root();
    put(sd / "data/screens/src/cnc/home.yaml", "id: old\n");
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    const auto upload = interface_files("cnc", "id: new\n");
    CHECK(import.begin(ContentRoot::sd, "cnc", total(upload)).ok());
    CHECK(write_all(import, upload).ok());
    import.abort();
    CHECK(!import.active());
    CHECK(get(sd / "data/screens/src/cnc/home.yaml") == "id: old\n");
    CHECK(!fs::exists(sd / "data/screens/src/.incoming-cnc"));
    // A stale incoming folder from an interrupted upload is discarded by the next begin.
    put(sd / "data/screens/src/.incoming-cnc/stale.yaml", "x");
    CHECK(import.begin(ContentRoot::sd, "cnc", 0).ok());
    CHECK(!fs::exists(sd / "data/screens/src/.incoming-cnc/stale.yaml"));
    import.abort();
    fs::remove_all(sd);
}
void offset_gap_is_rejected() {
    const auto sd = make_root();
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    const std::string bytes = "abcdef";
    CHECK(import.begin(ContentRoot::sd, "cnc", 6).ok());
    CHECK(import.write("a.yaml", 0, reinterpret_cast<const uint8_t*>(bytes.data()), 3, false).ok());
    const auto gap = import.write("a.yaml", 4, reinterpret_cast<const uint8_t*>(bytes.data()) + 3, 3, true);
    CHECK(gap.code == "content_offset_mismatch");
    CHECK(!import.active());  // the upload is discarded
    CHECK(!fs::exists(sd / "data/screens/src/.incoming-cnc"));
    CHECK(import.begin(ContentRoot::sd, "cnc", 6).ok());
    CHECK(import.write("b.yaml", 1, reinterpret_cast<const uint8_t*>(bytes.data()), 3, true).code == "content_offset_mismatch");
    fs::remove_all(sd);
}
void total_bytes_overflow_rejected() {
    const auto sd = make_root();
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    const std::string bytes = "abcdef";
    CHECK(import.begin(ContentRoot::sd, "cnc", 4).ok());
    CHECK(import.write("a.yaml", 0, reinterpret_cast<const uint8_t*>(bytes.data()), 6, true).code == "content_size_mismatch");
    // Short uploads cannot publish either.
    CHECK(import.begin(ContentRoot::sd, "cnc", 10).ok());
    CHECK(import.write("a.yaml", 0, reinterpret_cast<const uint8_t*>(bytes.data()), 6, true).ok());
    auto operation = op();
    CHECK(import.publish(operation).code == "content_size_mismatch");
    fs::remove_all(sd);
}
void invalid_metadata_is_not_published() {
    const auto sd = make_root();
    put(sd / "data/screens/src/cnc/home.yaml", "id: old\n");
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    // interface.yaml names another id than the folder.
    std::vector<Upload> upload{{"package.yaml", kPackage}, {"interface.yaml", interface_yaml("lathe")}};
    CHECK(import.begin(ContentRoot::sd, "cnc", total(upload)).ok());
    CHECK(write_all(import, upload).ok());
    auto operation = op();
    CHECK(import.publish(operation).code == "interface_metadata_invalid");
    CHECK(get(sd / "data/screens/src/cnc/home.yaml") == "id: old\n");
    CHECK(!fs::exists(sd / "data/screens/src/.incoming-cnc"));
    // A missing package.yaml is refused too.
    upload = {{"interface.yaml", interface_yaml("cnc")}};
    CHECK(import.begin(ContentRoot::sd, "cnc", total(upload)).ok());
    CHECK(write_all(import, upload).ok());
    CHECK(import.publish(operation).code == "package_metadata_missing");
    // The shared library has no metadata files.
    upload = {{"widgets/a.yaml", "id: a\n"}};
    CHECK(import.begin(ContentRoot::sd, "shared", total(upload)).ok());
    CHECK(write_all(import, upload).ok());
    CHECK(import.publish(operation).ok());
    CHECK(get(sd / "data/screens/src/shared/widgets/a.yaml") == "id: a\n");
    fs::remove_all(sd);
}
void invalid_folder_and_paths_rejected() {
    const auto sd = make_root();
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    CHECK(import.begin(ContentRoot::sd, "Bad", 0).code == "interface_folder_invalid");
    CHECK(import.begin(ContentRoot::sd, "../x", 0).code == "interface_folder_invalid");
    CHECK(import.begin(ContentRoot::builtin, "cnc", 0).code == "content_root_unavailable");
    CHECK(import.begin(ContentRoot::sd, "cnc", 1).ok());
    CHECK(import.begin(ContentRoot::sd, "cnc", 1).code == "content_update_busy");
    const uint8_t byte = 'x';
    CHECK(!import.write("../escape.yaml", 0, &byte, 1, true).ok());
    CHECK(!import.active());
    fs::remove_all(sd);
}
// The serial session drives FolderImport through begin / path / chunk / publish.
void serial_session_publishes_folder() {
    const auto sd = make_root();
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    ImportTransferWorker worker(import);
    const std::string body = "id: home\n";
    const std::vector<Upload> upload{{"package.yaml", kPackage}, {"interface.yaml", interface_yaml("cnc")}, {"home.yaml", body}};
    ImportWireRequest r;
    r.transfer = 1;
    r.operation = "begin";
    r.folder = "cnc";
    r.length = total(upload);
    CHECK(worker.apply(r, {7, 1}).ok());
    CHECK(!worker.apply(r, {7, 1}).ok());  // begin twice
    for (const auto& f : upload) {
        ImportWireRequest p;
        p.transfer = 1;
        p.operation = "path-begin";
        p.length = f.path.size();
        CHECK(worker.apply(p, {7, 1}).ok());
        p.operation = "path-fragment";
        p.offset = 0;
        p.payload = f.path;
        CHECK(worker.apply(p, {7, 1}).ok());
        ImportWireRequest c;
        c.transfer = 1;
        c.operation = "chunk";
        c.offset = 0;
        c.payload = f.bytes;
        c.last = true;
        CHECK(worker.apply(c, {7, 1}).ok());
    }
    ImportWireRequest pub;
    pub.transfer = 1;
    pub.operation = "publish";
    auto operation = op();
    CHECK(!worker.apply(pub, {7, 2}, &operation).ok());  // another internal key
    CHECK(worker.apply(pub, {7, 1}, &operation).ok());
    CHECK(get(sd / "data/screens/src/cnc/home.yaml") == body);
    // A new transfer can begin after publication.
    r.transfer = 2;
    r.folder = "lathe";
    r.length = 0;
    CHECK(worker.apply(r, {7, 3}).ok());
    r.operation = "abort";
    CHECK(worker.apply(r, {7, 3}).ok());
    fs::remove_all(sd);
}
struct TestFontStore final : FontImportStore {
    size_t written = 0;
    unsigned published = 0;
    Status create(const FontImportDescriptor&, uint64_t& generation) override { generation = 1; return {}; }
    Status append(const FontImportDescriptor&, uint64_t, uint64_t offset, const uint8_t*, size_t count) override {
        if (offset != written) return {"bad_offset", "test"};
        written += count;
        return {};
    }
    Status publish(const FontImportDescriptor&, uint64_t, const Cancelled& cancelled) override {
        if (cancelled && cancelled()) return {"cancelled", "test"};
        ++published;
        return {};
    }
};
// A font transfer and a folder transfer never share one session.
void serial_worker_isolates_font_and_folder_transfers() {
    const auto sd = make_root();
    ContentFiles files(sd.string(), "");
    FolderImport import(files);
    TestFontStore fonts;
    ImportTransferWorker worker(import, &fonts);
    ImportWireRequest r;
    r.transfer = 1;
    r.operation = "font-begin";
    r.font = {12, 48, std::string(64, 'a'), std::string(32, 'b')};
    CHECK(worker.apply(r, {8, 1}).ok());
    r.operation = "begin";
    r.folder = "other";
    r.length = 4;
    CHECK(!worker.apply(r, {8, 1}).ok());
    r.operation = "font-chunk";
    r.offset = 0;
    r.payload = std::string(48, 'x');
    CHECK(worker.apply(r, {8, 1}).ok());
    r.transfer = 2;
    r.operation = "begin";
    CHECK(!worker.apply(r, {8, 2}).ok());
    r.transfer = 1;
    r.operation = "publish";
    CHECK(worker.apply(r, {8, 1}).ok());
    CHECK(fonts.published == 1);
    r.transfer = 2;
    r.operation = "begin";
    CHECK(worker.apply(r, {8, 2}).ok());
    r.operation = "abort";
    CHECK(worker.apply(r, {8, 2}).ok());
    CHECK(!fs::exists(sd / "data/screens/src/.incoming-other"));
    fs::remove_all(sd);
}
}  // namespace

int main() {
    publish_creates_new_folder();
    publish_replaces_existing_folder_via_trash();
    abort_leaves_existing_folder_untouched();
    offset_gap_is_rejected();
    total_bytes_overflow_rejected();
    invalid_metadata_is_not_published();
    invalid_folder_and_paths_rejected();
    serial_session_publishes_folder();
    serial_worker_isolates_font_and_folder_transfers();
    if (failures) {
        std::cerr << failures << " folder-import check(s) failed\n";
        return 1;
    }
    std::cout << "{\"type\":\"result\",\"suite\":\"firmware_folder_import\",\"status\":\"passed\"}\n";
}
