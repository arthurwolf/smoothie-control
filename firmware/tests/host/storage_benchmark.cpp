// Synthetic card benchmark. Link the same test to both source revisions with
// the linker wrappers in screen_packs.mk. Count calls from linked code,
// not kernel operations inside libc. No device or mounted card is used.
#include "sc_platform/interface_catalogue.hpp"
#include "sc_platform/sd_shell.hpp"
#include <cstdarg>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

using namespace smoothie_control::platform;
namespace fs = std::filesystem;
namespace {
struct Metrics {
    unsigned stats = 0, directories = 0, read_opens = 0, accesses = 0;
    unsigned descriptor_stats = 0, reads = 0;
    size_t read_bytes = 0;
    size_t names = 0, name_bytes = 0, slots = 0;
} counts;
}

extern "C" int __real_stat(const char*, struct stat*);
extern "C" int __wrap_stat(const char* path, struct stat* info) {
    ++counts.stats;
    return __real_stat(path, info);
}
extern "C" int __real_fstat(int, struct stat*);
extern "C" int __wrap_fstat(int fd, struct stat* info) {
    ++counts.descriptor_stats;
    return __real_fstat(fd, info);
}
extern "C" ssize_t __real_read(int, void*, size_t);
extern "C" ssize_t __wrap_read(int fd, void* data, size_t count) {
    ++counts.reads;
    const auto got = __real_read(fd, data, count);
    if (got > 0) counts.read_bytes += size_t(got);
    return got;
}
extern "C" DIR* __real_opendir(const char*);
extern "C" DIR* __wrap_opendir(const char* path) {
    ++counts.directories;
    return __real_opendir(path);
}
extern "C" int __real_open(const char*, int, ...);
extern "C" int __wrap_open(const char* path, int flags, ...) {
    if ((flags & O_ACCMODE) == O_RDONLY) ++counts.read_opens;
    if (!(flags & O_CREAT)) return __real_open(path, flags);
    va_list args;
    va_start(args, flags);
    const auto mode = va_arg(args, int);
    va_end(args);
    return __real_open(path, flags, mode);
}

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
void write_fixture(const fs::path& path, const std::string& data) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(data.data(), data.size());
    out.close();
    require(bool(out), "fixture write");
}

template<class Run>
void measure(const char* operation, Run run) {
    counts = {};
    const auto start = std::clock();
    run();
    const auto elapsed = std::clock() - start;
    std::cout << "{\"type\":\"result\",\"operation\":\"" << operation
              << "\",\"cpu_us\":" << 1e6 * elapsed / CLOCKS_PER_SEC
              << ",\"stat\":" << counts.stats << ",\"read_open\":" << counts.read_opens
              << ",\"fstat\":" << counts.descriptor_stats << ",\"read\":" << counts.reads
              << ",\"read_bytes\":" << counts.read_bytes
              << ",\"opendir\":" << counts.directories << ",\"volume_accesses\":" << counts.accesses
              << ",\"required_names\":" << counts.names << ",\"name_text_bytes\":" << counts.name_bytes
              << ",\"string_slot_bytes\":" << counts.slots << "}" << std::endl;
}

void benchmark(const fs::path& root) {
    std::string payload(1048576, 0);
    for (size_t i = 0; i < payload.size(); ++i) payload[i] = char(i % 251);
    write_fixture(root / "source.bin", payload);
    std::string package = "schema_version: \"0.1\"\npackage_id: p\npackage_version: \"1\"\nentry_screen: home.yaml\nrequired_content:\n";
    const auto src = root / "data/screens/src";
    for (int i = 0; i < 256; ++i) {
        const auto name = "shared/library/screen-" + std::to_string(1000 + i) + ".yaml";
        package += "  - " + name + "\n";
        write_fixture(src / name, "id: example\n");
    }
    for (int i = 0; i < 8; ++i) {
        const auto folder = "panel" + std::to_string(i);
        write_fixture(src / folder / "package.yaml", package);
        write_fixture(src / folder / "interface.yaml", "schema_version: \"0.1\"\nid: " + folder + "\ntitle: Panel\ndescription: Example\n");
        write_fixture(src / folder / "home.yaml", "id: home\n");
    }
    const auto directory = root.string();
    ContentFiles files([&](ContentRoot volume, bool, const auto& work) {
        if (volume != ContentRoot::sd) return Status::failure("content_root_unavailable", "No flash fixture");
        ++counts.accesses;
        return work(directory);
    }, {});
    SdShell shell(files, [](uint64_t&, uint64_t&) { return false; });
    measure("catalogue", [&] {
        std::vector<InterfaceEntry> entries;
        require(InterfaceCatalogue().scan(files, entries).ok() && entries.size() == 8, "catalogue");
        for (const auto& entry : entries) {
            require(entry.valid() && entry.metadata.entry_screen == "home.yaml", "invalid entry");
            const auto& names = entry.metadata.required_content;
            counts.names += names.size();
            counts.slots += names.capacity() * sizeof(std::string);
            for (const auto& name : names) counts.name_bytes += name.size();
        }
        require(counts.stats && counts.directories && counts.read_opens, "missing instrumentation");
    });
    measure("list_all_pages", [&] {
        size_t start = 0;
        while (start < 256) {
            const auto line = shell.command({"1", "fs", "ls", "/data/screens/src/shared/library", std::to_string(start)});
            require(line.rfind("OK total=256 ", 0) == 0, "list failed");
            const auto offset = line.find(" next=");
            const auto next = offset == line.npos ? 256UL : std::stoul(line.substr(offset + 6));
            require(next > start && next <= 256, "list did not advance");
            auto cursor = line.find(' ', offset == line.npos ? 3 : offset + 1);
            for (; start < next; ++start) {
                require(cursor != line.npos, "missing entry");
                ++cursor;
                const auto prefix = "screen-" + std::to_string(1000 + start) + ".yaml:f:12:";
                require(line.compare(cursor, prefix.size(), prefix) == 0, "wrong list order or file size");
                cursor = line.find(';', cursor);
            }
            require(cursor != line.npos && cursor + 1 == line.size(), "truncated listing");
        }
    });
    std::string checksum;
    measure("crc_1mib", [&] {
        checksum = shell.command({"1", "fs", "crc", "/source.bin"});
        require(checksum.rfind("OK crc=", 0) == 0, "checksum failed");
    });
    measure("copy_1mib", [&] {
        for (size_t offset = 0; offset < payload.size(); offset += 65536) {
            const auto line = shell.command({"1", "fs", "cp", "/source.bin", "/copy.bin", std::to_string(offset), "65536"});
            require(line == "OK copied=65536 size=1048576", "copy failed");
        }
    });
    require(shell.command({"1", "fs", "crc", "/copy.bin"}) == checksum, "checksum mismatch");
    std::ifstream copy(root / "copy.bin", std::ios::binary);
    require(std::string(std::istreambuf_iterator<char>(copy), {}) == payload, "copy differs");
    fs::remove(src / "shared/library/screen-1210.yaml");
    require(InterfaceCatalogue().inspect(files, ContentRoot::sd, "panel0").error.code == "required_content_missing",
            "missed missing file");
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3 || std::string_view(argv[1]) != "--scratch") return 64;
    auto path = (fs::canonical(argv[2]) / "card-bench-XXXXXX").string();
    if (!mkdtemp(path.data())) return 1;
    try {
        benchmark(path);
        fs::remove_all(path);
        std::cout << R"({"type":"summary","status":"passed"})" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "{\"type\":\"error\",\"message\":\"" << e.what() << "\"}" << std::endl;
        return 1;
    }
}
