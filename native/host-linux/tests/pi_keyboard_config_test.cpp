#include "../src/pi_keyboard_config.hpp"
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
using namespace smoothie_control::linux_host;
static int checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main() {
    char path[] = "host-output/keyboard-config-XXXXXX";
    CHECK(::mkdtemp(path) != nullptr);
    const std::string dir(path), file = dir + "/pi-keyboard-layout";
    PiKeyboardConfig keyboard, other;
    CHECK(!keyboard.save(dir, "fr").ok);
    CHECK(other.load(dir).ok);
    auto initial = keyboard.load(dir);
    CHECK(initial.ok && !initial.value);
    CHECK(!keyboard.save(dir, "de").ok);
    CHECK(keyboard.save(dir, "fr").ok);
    CHECK(!other.save(dir, "us").ok);
    auto saved = keyboard.load(dir);
    CHECK(saved.ok && saved.value && *saved.value == "fr");
    CHECK(keyboard.save(dir, "us").ok);
    saved = keyboard.load(dir);
    CHECK(saved.ok && saved.value && *saved.value == "us");
    char replacement[] = "host-output/keyboard-copy-XXXXXX";
    CHECK(::mkdtemp(replacement) != nullptr);
    CHECK(other.load(replacement).ok && other.save(replacement, "us").ok);
    CHECK(!keyboard.save(replacement, "fr").ok);
    auto preserved = other.load(replacement);
    CHECK(preserved.ok && preserved.value == "us");
    CHECK(::unlink((std::string(replacement) + "/pi-keyboard-layout").c_str()) == 0);
    CHECK(::rmdir(replacement) == 0);
    CHECK(::unlink(file.c_str()) == 0 && !keyboard.save(dir, "fr").ok);
    CHECK(!::access(dir.c_str(), F_OK) && ::access(file.c_str(), F_OK) != 0);
    CHECK(keyboard.load(dir).ok && keyboard.save(dir, "us").ok);
    const int fd = ::open(file.c_str(), O_WRONLY | O_TRUNC | O_CLOEXEC);
    CHECK(fd >= 0);
    CHECK(::write(fd, "bad\n", 4) == 4 && ::close(fd) == 0);
    CHECK(!keyboard.load(dir).ok && !keyboard.save(dir, "fr").ok);
    const int existing = ::open(file.c_str(), O_RDONLY | O_CLOEXEC);
    char content[4] = {};
    CHECK(existing >= 0 && ::read(existing, content, sizeof content) == 4 && ::close(existing) == 0);
    CHECK(std::string(content, sizeof content) == "bad\n");
    CHECK(::unlink(file.c_str()) == 0);
    CHECK(::symlink("missing", file.c_str()) == 0);
    CHECK(!keyboard.load(dir).ok && !keyboard.save(dir, "fr").ok);
    CHECK(::unlink(file.c_str()) == 0);
    CHECK(::mkfifo(file.c_str(), 0600) == 0);
    CHECK(!keyboard.load(dir).ok && !keyboard.save(dir, "fr").ok);
    CHECK(::unlink(file.c_str()) == 0 && ::rmdir(dir.c_str()) == 0);
    CHECK(!keyboard.load(dir).ok && !keyboard.save(dir, "fr").ok);
    std::printf("Pi keyboard configuration: %d checks passed\n", checks);
}
