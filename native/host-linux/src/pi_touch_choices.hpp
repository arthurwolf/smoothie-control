#pragma once

#include "../input/evdev_input.hpp"
#include <algorithm>
#include <string>
#include <vector>

namespace smoothie_control::linux_host {
struct DisplayTouchChoice { std::string label; bool available; };
struct TouchChoiceOwner { std::uint32_t runtime, session, screen; };

inline std::string touch_status_message(bool open, bool selected, bool awaiting_release,
                                        bool position_known, bool suppressed_contact, bool stable_identity,
                                        const std::string& action_message) {
    std::string condition;
    if (open && awaiting_release) condition = "Release the touchscreen, then touch again.";
    else if (open && !position_known) condition = "Touch and release the screen to establish its position.";
    else if (open && suppressed_contact) condition = "The previous touch was ignored. Touch again.";
    else if (!open && selected) condition = "Saved touchscreen not connected.";
    else if (open && !stable_identity) condition = "This touchscreen has no stable identity to save.";
    if (condition.empty()) return action_message;
    if (action_message.empty() || action_message == condition) return condition;
    return condition + " " + action_message;
}

inline bool touch_choice_current(const std::optional<TouchChoiceOwner>& owner, std::uint32_t runtime,
                                 std::uint32_t session, std::optional<std::uint32_t> screen) {
    return owner && owner->session != 0 && owner->screen != 0 && screen &&
        owner->runtime == runtime && owner->session == session && owner->screen == *screen;
}

inline std::string bounded_touch_text(const std::string& value, std::size_t limit) {
    std::string result = value.size() > limit ? "..." : "";
    const auto first = value.size() > limit ? value.size() - limit : 0;
    for (std::size_t i = first; i < value.size(); ++i) {
        const auto c = static_cast<unsigned char>(value[i]);
        result += c >= 32 && c < 127 ? char(c) : '?';
    }
    return result;
}

inline std::vector<DisplayTouchChoice> display_touch_choices(const std::vector<TouchCandidate>& candidates) {
    std::vector<TouchIdentity> identities;
    std::vector<std::string> labels;
    for (const auto& candidate : candidates) {
        identities.push_back(candidate.identity);
        labels.push_back(bounded_touch_text(candidate.name, 16) + " · " + bounded_touch_text(candidate.identity.physical, 20) +
                         " · " + bounded_touch_text(candidate.identity.unique, 12));
    }
    std::vector<DisplayTouchChoice> result;
    for (std::size_t index = 0; index < candidates.size(); ++index) {
        const bool available = unique_touch_identity(candidates[index].identity, identities) >= 0 &&
            std::count(labels.begin(), labels.end(), labels[index]) == 1;
        result.push_back({labels[index] + (available ? "" : " · Cannot distinguish"), available});
    }
    return result;
}
}
