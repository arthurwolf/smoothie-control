#pragma once

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <optional>
#include <string>
#include <thread>
#include <utility>

namespace smoothie_control::linux_host {

// Linux reports requested and driver-observed levels separately. Neither
// a persisted percentage nor a successful write is a hardware readback.
inline std::string pi_backlight(const std::filesystem::path& devices, std::optional<int> percent) {
    namespace fs = std::filesystem;
    if (percent && (*percent < 5 || *percent > 100)) return "Brightness outside 5 to 100%";
    std::error_code ec;
    fs::directory_iterator it(devices, ec), end;
    if (ec || it == end) return "No backlight detected";
    const auto device = it->path();
    it.increment(ec);
    if (ec) return "Cannot check backlight devices";
    if (it != end) return "Multiple backlights. Brightness unchanged.";

    auto read = [&](const char* name) -> std::optional<int> {
        std::ifstream input(device / name);
        int level;
        char trailing;
        if (!(input >> level) || level < 0 || (input >> trailing) || !input.eof()) return {};
        return level;
    };
    const auto maximum = read("max_brightness");
    const auto requested = read("brightness");
    const auto actual = read("actual_brightness");
    if (!maximum || !*maximum || !requested || *requested > *maximum || !actual || *actual > *maximum)
        return "Cannot read display brightness";
    if (percent) {
        const auto level = std::max(1LL, (*maximum * static_cast<long long>(*percent) + 50) / 100);
        std::ofstream output(device / "brightness");
        output << level << '\n';
        output.close();
        if (!output) return "Brightness saved. Display write failed.";
        if (read("brightness") != level) return "Display brightness request unconfirmed";
    }
    const auto measured = percent ? read("actual_brightness") : actual;
    if (!measured || *measured > *maximum) return "Display brightness unknown";
    const auto value = (*measured * 100LL + *maximum / 2) / *maximum;
    return "Last reported brightness: " + std::to_string(value) + "%";
}

// Coalesce repeated adjustments without blocking controller input or
// publishing results from an older request after another edit.
class PiBacklight {
    std::future<std::string> active_;
    std::optional<int> queued_;
    std::optional<std::string> failure_;

public:
    void request(std::optional<int> percent) {
        if (active_.valid()) { queued_ = percent; return; }
        failure_.reset();
        try {
            std::packaged_task<std::string()> task([percent] {
                return pi_backlight("/sys/class/backlight", percent);
            });
            auto future = task.get_future();
            std::thread(std::move(task)).detach();
            active_ = std::move(future);
        } catch (...) {
            failure_ = "Could not start brightness check";
        }
    }

    std::optional<std::string> take() {
        if (failure_) return std::exchange(failure_, std::nullopt);
        if (!active_.valid() || active_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return {};
        std::string report;
        try { report = active_.get(); }
        catch (...) { report = "Display brightness unknown"; }
        if (!queued_) return report;
        request(std::exchange(queued_, std::nullopt));
        return {};
    }
};

} // namespace smoothie_control::linux_host
