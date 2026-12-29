// Compile the production loader in this translation unit so malformed paths can
// be tested without initializing a display or changing a real appliance.
#include "../src/sd_host.cpp"
#include <cassert>
#include <cstdio>

namespace smoothie_control::linux_host {
int test_state_read() {
    char name[] = "host-output/state-read-XXXXXX";
    assert(::mkdtemp(name));
    const std::string dir(name), path = dir + "/config";
    std::string text;
    assert(read_settings(path, text) == ConfigRead::missing);
    int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    assert(fd >= 0 && ::write(fd, "test\n", 5) == 5 && ::close(fd) == 0);
    assert(read_settings(path, text) == ConfigRead::loaded && text == "test\n");
    assert(::unlink(path.c_str()) == 0 && ::symlink("missing", path.c_str()) == 0);
    text.clear(); assert(read_settings(path, text) == ConfigRead::invalid);
    assert(::unlink(path.c_str()) == 0 && ::mkfifo(path.c_str(), 0600) == 0);
    assert(read_settings(path, text) == ConfigRead::invalid);
    assert(::unlink(path.c_str()) == 0 && ::mkdir(path.c_str(), 0700) == 0);
    assert(read_settings(path, text) == ConfigRead::invalid);
    assert(::rmdir(path.c_str()) == 0);
    fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    assert(fd >= 0 && ::ftruncate(fd, platform::SettingsStore::max_file_bytes + 1) == 0 && ::close(fd) == 0);
    assert(read_settings(path, text) == ConfigRead::invalid);
    assert(::unlink(path.c_str()) == 0 && ::rmdir(dir.c_str()) == 0);
    std::puts("Pi state-file loader: missing, valid, symlink, FIFO, directory and oversized cases passed");
    return 0;
}
}
int main() { return smoothie_control::linux_host::test_state_read(); }
