// Linux panel only. Test a private card tree without touching a controller.
#include "sc_platform/content_files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sys/stat.h>
#include <unistd.h>

#if !defined(__linux__) || !SC_PI_CONTENT_READS
#error This test requires the Linux panel content reader
#endif

namespace fs = std::filesystem;
using namespace smoothie_control::platform;

namespace {
ContentPath card(std::string path) { return {ContentRoot::sd, std::move(path)}; }
void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}
void write(const fs::path& path, const std::string& value) {
    std::ofstream file(path, std::ios::binary);
    file << value;
    file.close();
    require(bool(file), "write " + path.string());
}

void reject_file(ContentFiles& files, const std::string& name, const FileStamp& expected) {
    std::vector<uint8_t> bytes;
    const auto path = card(name);
    FileStamp stamp{};
    bool directory = false;
    require(!files.stat(path, stamp).ok() && !files.is_directory(path, directory).ok(), "metadata " + name);
    require(!files.read(path, 1024, bytes).ok(), "read " + name);
    require(!files.read_range(path, 0, 1, bytes).ok(), "range " + name);
    require(!files.read_range_if(path, 0, 1, bytes, &expected).ok(), "conditional range " + name);
    bool consumed = false;
    require(!files.read_blocks(path, expected, [&](const uint8_t*, size_t) { consumed = true; }).ok()
            && !consumed, "block read " + name);
}

void reject_directory(ContentFiles& files, const std::string& name) {
    auto path = card(name);
    std::vector<DirectoryEntry> entries;
    size_t count = 0;
    require(!files.list(path, 32, entries).ok() && entries.empty(), "list " + name);
    require(!files.contains_files(path, {"home.yaml"}), "grouped lookup " + name);
    require(!files.visit_page(path, 32, 0, count, [](const auto&) { return true; }).ok(), "page " + name);
}

void exercise(const fs::path& work) {
    const auto root = work / "card";
    const std::string folder = "data/screens/src/printer";
    const auto package = root / folder;
    fs::create_directories(package / "icons");
    write(package / "home.yaml", "screen");
    write(package / "package.yaml", "entry");
    write(package / "icons/icon", "");
    require(::mkfifo((package / "pipe").c_str(), 0600) == 0, "create FIFO");
    fs::create_symlink("home.yaml", package / "file-link");
    fs::create_symlink("missing", package / "broken");
    fs::create_symlink("loop", package / "loop");
    fs::create_directory_symlink(package, root / "alias");
    fs::create_directory_symlink(root, work / "card-link");
    fs::create_directory_symlink(work, work / "parent-link");

    ContentFiles files(root.string() + "/", "");
    FileStamp stamp;
    const auto home = card(folder + "/home.yaml");
    std::vector<uint8_t> bytes;
    require(files.stat(home, stamp).ok() && stamp.size == 6, "ordinary stamp");
    require(files.read(home, 6, bytes).ok() && std::string(bytes.begin(), bytes.end()) == "screen", "ordinary read");
    require(files.read(home, 5, bytes).code == "content_too_large", "limit");
    require(files.read_range_if(home, 1, 3, bytes, &stamp).ok() &&
            std::string(bytes.begin(), bytes.end()) == "cre", "conditional range");
    require(files.read(card(folder + "/icons/icon"), 0, bytes).ok() && bytes.empty(), "empty asset");
    FileStamp stale{stamp.size, stamp.mtime + 1};
    require(files.read_range_if(home, 1, 3, bytes, &stale).code == "content_changed", "stale stamp");
    std::vector<DirectoryEntry> entries;
    require(files.list(card(""), 32, entries).ok() && entries.size() == 1 && entries[0].name == "data",
            "root enumeration");
    require(files.list(card(folder), 32, entries).ok() && entries.size() == 3 &&
            entries[0].name == "home.yaml" && entries[1].name == "icons" && entries[1].is_directory &&
            entries[2].name == "package.yaml", "sorted regular entries");
    require(files.contains_files(card(folder), {"home.yaml", "package.yaml"}), "ordinary grouped lookup");
    require(!files.contains_files(card(folder), {"file-link"}) &&
            !files.contains_files(card(folder), {"pipe"}), "special grouped lookup");
    size_t total = 0;
    std::vector<std::string> page;
    require(files.visit_page(card(folder), 32, 1, total, [&](const auto& entry) {
        page.push_back(entry.name);
        return true;
    }).ok() && total == 3 && page == std::vector<std::string>{"icons", "package.yaml"}, "sorted page");
    for (const auto* leaf : {"file-link", "pipe", "broken", "loop"}) {
        reject_file(files, folder + "/" + leaf, stamp);
        reject_directory(files, folder + "/" + leaf);
    }
    reject_directory(files, "alias");
    reject_file(files, "alias/home.yaml", stamp);
    for (const auto& bad : {work / "card-link", work / "parent-link/card"}) {
        ContentFiles linked(bad.string(), "");
        reject_file(linked, home.relative, stamp);
        reject_directory(linked, folder);
    }

    // A block scan reopens after 16 chunks. A replacement link to the same
    // inode would pass a size and modification-time check on its own.
    const auto large = card(folder + "/large");
    write(root / large.relative, std::string(65537, 'x'));
    require(files.stat(large, stamp).ok(), "large stamp");
    size_t consumed = 0;
    const auto result = files.read_blocks(large, stamp, [&](const uint8_t*, size_t size) {
        consumed += size;
        if (consumed == 65536) {
            fs::rename(package / "large", package / "original");
            fs::create_symlink("original", package / "large");
        }
    });
    require(!result.ok() && consumed == 65536, "followed replacement link on block reopen");
}
} // namespace

int main() {
    try {
        auto pattern = (fs::temp_directory_path() / "pi-content-XXXXXX").string();
        require(::mkdtemp(pattern.data()) != nullptr, "create private card");
        const fs::path work(pattern);
        ScopeExit cleanup([&] { std::error_code ec; fs::remove_all(work, ec); });
        ::alarm(30); // Opening a FIFO without a writer must never wait for one.
        exercise(work);
        ::alarm(0);
        std::cout << "{\"type\":\"result\",\"suite\":\"pi-content-reads\",\"status\":\"passed\"}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Pi content reads: " << error.what() << '\n';
        return 1;
    }
}
