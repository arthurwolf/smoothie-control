#include "../src/sd_host.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <sys/stat.h>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>

using smoothie_control::linux_host::SdHost;
namespace fs = std::filesystem;

static std::string read(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

static void write(const fs::path& path, const std::string& value) {
    std::ofstream output(path, std::ios::binary);
    output << value;
    assert(output.good());
}

int main(int argc, char** argv) {
    assert(argc == 3);
    const fs::path root = argv[1];
    const fs::path state = root / "state";
    fs::create_directories(root / "data/screens/src");
    fs::create_directories(state);
    SdHost host;
    std::string error;
    assert(host.open(root.string(), state.string(), argv[2], error));

    const std::string valid = "version: 1\ngeneration: v1\ntransport: serial\n"
                              "endpoint: /dev/ttyFixture\naxes: XYZ\n";
    const auto profile = state / "machine.yaml";
    assert(host.machine_profile().ok && !host.machine_profile().value);
    assert(host.save_machine_profile(valid).ok);
    assert(read(profile) == valid);
    assert(host.machine_profile().ok && host.machine_profile().value);
    const std::string replacement = "version: 1\ngeneration: v1\ntransport: serial\n"
                                    "endpoint: /dev/ttyReplacement\naxes: XYZ\n";
    SdHost other;
    assert(other.open(root.string(), state.string(), argv[2], error));
    assert(other.machine_profile().ok);
    const int held = ::open(state.c_str(), O_DIRECTORY | O_RDONLY);
    assert(held >= 0 && ::flock(held, LOCK_EX | LOCK_NB) == 0);
    assert(!host.save_machine_profile(replacement).ok);
    assert(read(profile) == valid);
    assert(::close(held) == 0);
    assert(host.save_machine_profile(replacement).ok);
    const auto stale = other.save_machine_profile(valid);
    assert(!stale.ok && stale.error.code == "machine_profile_changed");
    assert(other.machine_profile().ok);
    assert(other.save_machine_profile(replacement).ok);
    assert(read(profile) == replacement);
    assert(!host.save_machine_profile(valid + "unknown: true\n").ok);
    assert(read(profile) == replacement);

    const std::string future = "version: 99\n";
    write(profile, future);
    assert(!host.save_machine_profile(valid).ok);
    assert(read(profile) == future);
    fs::remove(profile);
    const auto target = state / "target.yaml";
    write(target, valid);
    fs::create_symlink(target.filename(), profile);
    assert(!host.save_machine_profile(valid).ok);
    assert(fs::is_symlink(profile) && read(target) == valid);
    fs::remove(profile);
    assert(::mkfifo(profile.c_str(), 0600) == 0);
    assert(!host.save_machine_profile(valid).ok);
    assert(fs::is_fifo(profile));
    for (const auto& entry : fs::directory_iterator(state)) {
        assert(entry.path().filename().string().find(".machine-profile-") != 0);
        assert(entry.path().filename().string().find(".pi-record-") != 0);
    }
}
