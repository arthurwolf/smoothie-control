#include "../src/pi_touch_config.hpp"
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
using namespace smoothie_control::linux_host;
static int checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main() {
    char path[] = "host-output/touch-config-XXXXXX";
    CHECK(::mkdtemp(path) != nullptr);
    const std::string dir(path), file = dir + "/pi-touch-device";
    const TouchIdentity first{3, 10, 20, 1, "serial-a", "usb-port-1"};
    PiTouchConfig touch, concurrent;
    CHECK(!touch.save(dir, first, true).ok);
    CHECK(concurrent.load(dir).ok);
    auto empty = touch.load(dir);
    CHECK(empty.ok && !empty.value);
    CHECK(!touch.save(dir, {3, 10, 20, 1, "", "path"}).ok);
    CHECK(!touch.save(dir, {3, 10, 20, 1, "serial", ""}).ok);
    CHECK(!touch.save(dir, {3, 10, 20, 1, std::string(255, 'x'), "path"}).ok);
    CHECK(!touch.save(dir, {3, 10, 20, 1, std::string("a\0b", 3), "path"}).ok);
    CHECK(touch.save(dir, first).ok);
    CHECK(!concurrent.save(dir, first, true).ok);
    auto saved = touch.load(dir);
    CHECK(saved.ok && saved.value && unique_touch_identity(first, {*saved.value}) == 0);
    const TouchIdentity second{4, 11, 21, 2, std::string(254, 'x'), "usb-port-2"};
    char copy[] = "host-output/touch-copy-XXXXXX";
    CHECK(::mkdtemp(copy) != nullptr);
    CHECK(concurrent.load(copy).ok && concurrent.save(copy, first).ok);
    CHECK(!touch.save(copy, second, true).ok);
    auto preserved = concurrent.load(copy);
    CHECK(preserved.ok && preserved.value && unique_touch_identity(first, {*preserved.value}) == 0);
    CHECK(::unlink((std::string(copy) + "/pi-touch-device").c_str()) == 0 && ::rmdir(copy) == 0);
    CHECK(touch.save(dir, second).ok);
    saved = touch.load(dir);
    CHECK(saved.ok && saved.value && unique_touch_identity(second, {*saved.value}) == 0);
    const int fd = ::open(file.c_str(), O_WRONLY | O_TRUNC | O_CLOEXEC);
    CHECK(fd >= 0 && ::write(fd, "bad\n", 4) == 4 && ::close(fd) == 0);
    CHECK(!touch.load(dir).ok && !touch.save(dir, first).ok);
    const int existing = ::open(file.c_str(), O_RDONLY | O_CLOEXEC);
    char content[4]{};
    CHECK(existing >= 0 && ::read(existing, content, sizeof content) == 4 && ::close(existing) == 0);
    CHECK(std::string(content, sizeof content) == "bad\n");
    CHECK(!concurrent.load(dir).ok);
    CHECK(touch.save(dir, first, true).ok);
    CHECK(!concurrent.save(dir, second, true).ok);
    saved = touch.load(dir);
    CHECK(saved.ok && saved.value && unique_touch_identity(first, {*saved.value}) == 0);
    const int future = ::open(file.c_str(), O_WRONLY | O_TRUNC | O_CLOEXEC);
    CHECK(future >= 0 && ::write(future, "SC_TOUCH_2\n", 11) == 11 && ::close(future) == 0);
    CHECK(!touch.save(dir, first, true).ok);
    CHECK(!touch.load(dir).ok && !touch.save(dir, first, true).ok);
    const int oversized = ::open(file.c_str(), O_WRONLY | O_TRUNC | O_CLOEXEC);
    const std::string too_large(1200, 'x');
    CHECK(oversized >= 0 && ::write(oversized, too_large.data(), too_large.size()) == static_cast<ssize_t>(too_large.size()) && ::close(oversized) == 0);
    CHECK(!touch.save(dir, first, true).ok);
    CHECK(::unlink(file.c_str()) == 0);
    CHECK(::symlink("missing", file.c_str()) == 0);
    CHECK(!touch.load(dir).ok && !touch.save(dir, first, true).ok);
    CHECK(::unlink(file.c_str()) == 0 && ::mkfifo(file.c_str(), 0600) == 0);
    CHECK(!touch.load(dir).ok && !touch.save(dir, first, true).ok);
    CHECK(::unlink(file.c_str()) == 0 && ::rmdir(dir.c_str()) == 0);
    CHECK(!touch.load(dir).ok && !touch.save(dir, first).ok);
    std::printf("Pi touchscreen selection: %d checks passed\n", checks);
}
