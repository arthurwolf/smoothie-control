#include "../src/pi_backlight.hpp"
#include "../src/pi_screen_idle.hpp"
#include <cassert>
#include <cstdlib>

int main() {
    using namespace std::chrono;
    const auto start = steady_clock::now();
    smoothie_control::linux_host::PiScreenIdle idle(start);
    idle.update(start + seconds(15) - milliseconds(1), 15, true);
    assert(!idle.blank());
    idle.update(start + seconds(15), 15, true);
    assert(idle.blank());
    assert(idle.pointer(start + seconds(16), true, false));
    assert(idle.blank());
    idle.update(start + seconds(16), 15, true);
    assert(!idle.blank());
    idle.update(start + seconds(50), 15, true);
    assert(!idle.blank());
    assert(idle.pointer(start + seconds(51), false, false));
    assert(idle.pointer(start + seconds(52), false, true));
    assert(!idle.pointer(start + seconds(53), true, false));
    assert(!idle.pointer(start + seconds(54), false, true));
    idle.update(start + seconds(70), 15, true);
    assert(idle.blank());
    assert(idle.key(start + seconds(71), true, false));
    assert(idle.pointer(start + seconds(71), true, false));
    idle.update(start + seconds(71), 15, true);
    assert(!idle.blank());
    assert(idle.pointer(start + seconds(72), false, true));
    assert(idle.key(start + seconds(72), true, true));
    assert(idle.key(start + seconds(73), false, false));
    assert(!idle.key(start + seconds(74), true, false));
    idle.update(start + seconds(100), 15, false);
    assert(!idle.blank());
    idle.update(start + seconds(115), 15, true);
    assert(idle.blank());
    idle.update(start + seconds(116), 0, true);
    assert(!idle.blank());
    using smoothie_control::linux_host::pi_backlight;
    namespace fs = std::filesystem;
    char name[] = "host-output/backlight-XXXXXX";
    assert(::mkdtemp(name));
    const fs::path root(name);
    const auto panel = root / "synthetic";
    assert(pi_backlight(root, 50) == "No backlight detected");
    fs::create_directory(panel);
    auto write = [&](const char* file, const char* text) {
        std::ofstream output(panel / file);
        output << text << '\n';
        output.close();
        assert(output);
    };
    auto level = [&]() {
        std::ifstream input(panel / "brightness");
        int value = -1;
        input >> value;
        return value;
    };
    write("brightness", "3");
    write("max_brightness", "7");
    assert(pi_backlight(root, 50) == "Cannot read display brightness");
    write("actual_brightness", "3");
    assert(pi_backlight(root, {}) == "Last reported brightness: 43%");
    assert(level() == 3);
    // The synthetic driver does not follow the requested value.
    assert(pi_backlight(root, 50) == "Last reported brightness: 43%");
    assert(level() == 4);
    for (int invalid : {-1, 0, 4, 101}) {
        assert(pi_backlight(root, invalid) == "Brightness outside 5 to 100%");
        assert(level() == 4);
    }
    assert(pi_backlight(root, 5) == "Last reported brightness: 43%");
    assert(level() == 1);
    fs::create_directory(root / "second");
    assert(pi_backlight(root, 100) == "Multiple backlights. Brightness unchanged.");
    assert(level() == 1);
    fs::remove(root / "second");
    for (auto invalid : {"0", "-1", "3x", "2", "99999999999999999"}) {
        write("max_brightness", invalid);
        assert(pi_backlight(root, 100) == "Cannot read display brightness");
        assert(level() == 1);
    }
    for (auto file : {"brightness", "max_brightness", "actual_brightness"}) fs::remove(panel / file);
    fs::remove(panel);
    fs::remove(root);
}
