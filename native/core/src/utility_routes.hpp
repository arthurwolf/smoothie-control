#pragma once
#include "internal.hpp"
#include <smoothie_control/press_recognizer.hpp>

namespace smoothie_control::detail::utilities {
// The installed gesture library's route contract. A utility can be a destination
// without hiding it from history (brightness and machine controls).
struct Route {
    const char* path;
    const char* list;
    bool transient;
    bool matches(const ContentPath& candidate) const { return candidate == path; }
    bool owns(const ContentPath& candidate, const std::string& id) const {
        return list && matches(candidate) && id == list;
    }
};
inline constexpr Route context{"shared/gestures-v1/context.yaml", nullptr, true};
inline constexpr Route favorites{"shared/gestures-v1/favorites.yaml", nullptr, true};
inline constexpr Route help{"shared/gestures-v1/gesture-help.yaml", "gesture_help_entries", true};
inline constexpr Route item{"shared/gestures-v1/item-help.yaml", nullptr, true};
inline constexpr Route reorder{"shared/gestures-v1/reorder.yaml", "reorder_entries", true};
inline constexpr Route controls{"shared/gestures-v1/machine-controls.yaml", nullptr, false};
inline constexpr Route brightness{"shared/gestures-v1/brightness.yaml", nullptr, false};
inline constexpr Route screen{"shared/gestures-v1/screen-context.yaml", "screen_context_entries", false};
inline constexpr Route status{"shared/gestures-v1/machine-status.yaml", nullptr, false};
inline constexpr const Route* routes[] = {
    &context, &favorites, &help, &item, &reorder, &controls, &brightness, &screen, &status
};

inline bool transient(const ContentPath& path) {
    for (const auto* route : routes) if (route->transient && route->matches(path)) return true;
    return false;
}

inline std::string destination(GestureAction::Kind kind) {
    using K = GestureAction::Kind;
    switch (kind) {
        case K::context_menu: return context.path;
        case K::favorites: return favorites.path;
        case K::gesture_help: return help.path;
        case K::item_help: return item.path;
        case K::machine_controls: return controls.path;
        case K::brightness: return brightness.path;
        default: return {};
    }
}
}
