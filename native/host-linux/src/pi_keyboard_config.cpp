#include "pi_keyboard_config.hpp"

namespace smoothie_control::linux_host {
namespace {
using ReadResult = Result<std::optional<std::string>>;
using SaveResult = Result<std::string>;
bool supported(const std::string& layout) { return layout == "us" || layout == "fr"; }
}

ReadResult PiKeyboardConfig::load(const std::string& state_dir) {
    writable_ = false;
    if (!record_.load(state_dir))
        return ReadResult::failure(sc_error("keyboard_config_unreadable", "Could not read keyboard layout"));
    std::optional<std::string> layout;
    if (const auto& data = record_.bytes()) {
        if (data->size() != 3 || data->back() != '\n')
            return ReadResult::failure(sc_error("keyboard_config_invalid", "Keyboard layout record is invalid"));
        layout.emplace(data->begin(), data->begin() + 2);
        if (!supported(*layout))
            return ReadResult::failure(sc_error("keyboard_config_invalid", "Keyboard layout record is invalid"));
    }
    writable_ = true;
    return ReadResult::success(std::move(layout));
}

SaveResult PiKeyboardConfig::save(const std::string& state_dir, const std::string& layout) {
    if (!supported(layout))
        return SaveResult::failure(sc_error("keyboard_layout_invalid", "Choose a supported keyboard layout"));
    if (!writable_)
        return SaveResult::failure(sc_error("keyboard_config_unreadable", "Reload the keyboard layout before saving"));
    const auto saved = record_.save(state_dir, layout + "\n");
    if (saved == Publication::failed)
        return SaveResult::failure(sc_error("keyboard_config_write_failed", "Check storage and reload the keyboard layout"));
    if (saved == Publication::uncertain) {
        writable_ = false;
        return SaveResult::failure(sc_error("keyboard_config_durability_unknown", "Keyboard layout save is unconfirmed"));
    }
    return SaveResult::success(layout);
}
}
