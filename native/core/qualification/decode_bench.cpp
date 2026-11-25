// Timing of the screen decode stages on real demo files: YAML parse and typed decode.
// Relative stage costs only; host speed differs from the ESP32.
#include "internal.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace smoothie_control;
using namespace smoothie_control::detail;
using Clock = std::chrono::steady_clock;
static double ms(Clock::time_point a) { return std::chrono::duration<double, std::milli>(Clock::now() - a).count(); }
int main(int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        std::ifstream in(argv[i], std::ios::binary);
        Bytes bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Limits limits;
        double parse = 0, typed = 0;
        const int runs = 5;
        for (int r = 0; r < runs; ++r) {
            auto t = Clock::now();
            auto parsed = read_yaml_document(bytes, limits, "x.yaml");
            parse += ms(t);
            if (!parsed.ok) { std::cerr << argv[i] << ": parse " << parsed.error.message << "\n"; break; }
            t = Clock::now();
            auto decoded = screen_from_document(parsed.value.value, std::move(parsed.value.locations), limits, "x.yaml", nullptr);
            typed += ms(t);
            if (!decoded.ok) { std::cerr << argv[i] << ": decode " << decoded.error.message << "\n"; break; }
        }
        std::cout << argv[i] << " yaml=" << bytes.size() << " parse_ms=" << parse / runs << " typed_ms=" << typed / runs << "\n";
    }
}
