#include "sc_platform/screen_cache_files.hpp"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
using smoothie_control::platform::ScreenCacheFiles;

int main() {
    const char *scratch = std::getenv("SC_VALIDATION_SCRATCH");
    assert(scratch);
    std::string pattern = std::string(scratch) + "/screen-cache-XXXXXX";
    std::vector<char> path(pattern.begin(), pattern.end()); path.push_back('\0');
    char *created = mkdtemp(path.data()); assert(created);
    const std::string root(created), key(64, 'a'), other(64, 'b');
    const std::vector<uint8_t> first{1, 2, 3}, second{4, 5};
    std::vector<uint8_t> out;
    ScreenCacheFiles cache(root, std::string(64, 'c'), 1024);
    ScreenCacheFiles wrong_owner(root, std::string(64, 'd'), 1024);
    ScreenCacheFiles invalid_owner(root, "invalid", 1024);
    assert(!cache.read(key, 0, out));
    assert(!invalid_owner.write(key, first));
    assert(!cache.write("../invalid", first));
    assert(!cache.write(key, {}));
    assert(!cache.write(key, std::vector<uint8_t>(1025)));
    // An unrelated pre-existing directory is not adopted or altered.
    const auto foreign = root + "/.smoothie-screen-cache-0";
    assert(mkdir(foreign.c_str(), 0700) == 0);
    { std::ofstream f(foreign + "/owner"); f << "user data"; }
    assert(cache.write(key, first));
    assert(!cache.read(key, 0, out));
    assert(cache.read(key, 4, out) && out == first);
    assert(!wrong_owner.read(key, 4, out));
    ScreenCacheFiles narrow(root, std::string(64, 'c'), 2);
    assert(!narrow.read(key, 4, out));
    assert(!narrow.write(other, first));
    assert(cache.write(key, second));
    assert(cache.read(key, 4, out) && out == first); // first file is preserved
    assert(cache.read(key, 5, out) && out == second);
    assert(!cache.read(other, 4, out));
    assert(!cache.read(key, ScreenCacheFiles::candidates, out));
    std::ifstream foreign_owner(foreign + "/owner");
    std::string preserved; std::getline(foreign_owner, preserved);
    assert(preserved == "user data");
    // A partial old candidate does not prevent publishing a later candidate.
    const auto partial = root + "/.smoothie-screen-cache-1/" + other + "-0";
    { std::ofstream f(partial, std::ios::binary); f.put('x'); }
    assert(cache.write(other, first));
    assert(cache.read(other, 4, out) && out == std::vector<uint8_t>{'x'});
    assert(cache.read(other, 5, out) && out == first);
    // A linked candidate directory must never redirect cache writes.
    const auto outside = root + "/outside";
    assert(mkdir(outside.c_str(), 0700) == 0);
    const auto linked = root + "/.smoothie-screen-cache-2";
    assert(symlink(outside.c_str(), linked.c_str()) == 0);
    assert(wrong_owner.write(key, first));
    assert(wrong_owner.read(key, 12, out) && out == first);
    assert(access((outside + "/owner").c_str(), F_OK) != 0);
    // Publication must stop when the volume cannot mark an owned directory hidden.
    const auto hidden_root = root + "/hidden-check";
    assert(mkdir(hidden_root.c_str(), 0700) == 0);
    unsigned attempts = 0;
    ScreenCacheFiles cannot_hide(hidden_root, std::string(64, 'e'), 1024,
                                [&](const std::string &) { ++attempts; return false; });
    assert(!cannot_hide.write(key, first));
    assert(attempts != 0);
    for (std::size_t i = 0; i < ScreenCacheFiles::candidates; ++i)
        assert(!cannot_hide.read(key, i, out));
    ScreenCacheFiles can_hide(hidden_root, std::string(64, 'e'), 1024,
                             [](const std::string &) { return true; });
    assert(can_hide.write(key, first));
    assert(can_hide.read(key, 0, out) && out == first);
    // Exhaust all four owned namespaces without replacing any existing entry.
    // A full cache must reject a new record so the caller can use SD source.
    const auto full_root = root + "/full-check";
    assert(mkdir(full_root.c_str(), 0700) == 0);
    ScreenCacheFiles full(full_root, std::string(64, 'f'), 1024);
    for (char digit = '0'; digit <= '7'; ++digit)
        for (std::size_t i = 0; i < ScreenCacheFiles::candidates; ++i)
            assert(full.write(std::string(64, digit), first));
    assert(!full.write(std::string(64, '8'), second));
    for (char digit = '0'; digit <= '7'; ++digit)
        for (std::size_t i = 0; i < ScreenCacheFiles::candidates; ++i)
            assert(full.read(std::string(64, digit), i, out) && out == first);
    std::cout << "{\"type\":\"result\",\"scenario\":\"screen_cache_files\",\"status\":\"passed\"}\n";
}
