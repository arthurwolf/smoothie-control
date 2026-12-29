#pragma once

#include "pi_probe_preferences.hpp"

namespace smoothie_control::linux_host {

// Keep the warning in sync even when a writer completes for an owner that
// is no longer selected. Its completion must not populate the new owner's
// settings, but the panel must retire the old "pending" indication.
class PiProbeExit {
public:
    JsonValue capture(const PiProbePreferences& service) {
        auto view = service.view();
        const auto& fields = std::get<JsonValue::Object>(view.data);
        pending_ = std::get<bool>(fields.at("pending").data);
        unsaved_ = std::get<bool>(fields.at("unsaved_present").data);
        return view;
    }

    bool changed(const PiProbePreferences& service) const {
        return pending_ != service.pending() || unsaved_ != service.has_unsaved();
    }

    // Authorization must consult the live service, even before a repaint.
    static const char* warning(const std::optional<PiProbePreferences>& service) {
        if (!service) return nullptr;
        if (service->pending()) return "Probe settings pending. Wait before leaving.";
        if (service->has_unsaved()) return "Unsaved probe edits. Review them before leaving.";
        return nullptr;
    }

private:
    bool pending_ = false, unsaved_ = false;
};

} // namespace smoothie_control::linux_host
