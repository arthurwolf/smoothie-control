#pragma once

#include "pi_travel_form.hpp"
#include "pi_travel_store.hpp"
#include "pi_travel_observation.hpp"
#include <charconv>
#include <chrono>
#include <future>
#include <thread>

namespace smoothie_control::linux_host {

// All editor state belongs to the event loop. Only the immutable request
// crosses the thread boundary. Never wait for an unresponsive card on exit.
class TravelEditor {
    using Outcome = Result<TravelRecord>;
    std::future<Outcome> work_;
    std::optional<SavedMachineProfile> profile_;
    TravelRevision reviewed_;
    std::string path_;
    bool writable_ = false;
    bool saving_ = false;
    bool reload_ = false;
    std::uint64_t revision_ = 0;
    std::string message_;
    std::string summary_;
    std::optional<TravelDraft> staged_;
    std::string preview_;
    JsonValue::Object saved_fields_;
    std::optional<PiTravel> limits_;
    std::string diagnostic_;
    using Clock = std::chrono::steady_clock;
    std::optional<Clock::time_point> position_time_;
    bool position_fresh(Clock::time_point now) const {
        return position_time_ && profile_ && now >= *position_time_ &&
            now - *position_time_ < std::chrono::milliseconds(profile_->config.telemetry_policy.stale_after_ms);
    }

    static std::string decimal(double value) {
        char buffer[352];
        auto result = std::to_chars(buffer, buffer + sizeof buffer, value, std::chars_format::fixed);
        if (result.ec != std::errc{}) return {};
        return {buffer, result.ptr};
    }

    void start(std::optional<Bytes> candidate) {
        saving_ = candidate.has_value();
        writable_ = false;
        message_ = saving_ ? "Saving travel limits…" : "Reading travel limits…";
        try {
            std::packaged_task<Outcome()> task([path = path_, profile = *profile_,
                    expected = reviewed_, bytes = std::move(candidate)] {
                if (!bytes) return TravelStore::read(path, profile);
                return TravelStore::save(path, profile, expected, *bytes);
            });
            auto future = task.get_future();
            std::thread(std::move(task)).detach();
            work_ = std::move(future);
        } catch (...) {
            message_ = "Could not start travel storage operation";
        }
    }

public:
    explicit TravelEditor(std::string path) : path_(std::move(path)) {}

    void select(const SavedMachineProfile& profile) {
        staged_.reset();
        saved_fields_.clear();
        limits_.reset();
        diagnostic_.clear();
        profile_ = profile;
        reviewed_ = {};
        summary_.clear();
        ++revision_;
        writable_ = false;
        // A previous controller's result must never populate this editor.
        if (work_.valid()) {
            reload_ = true;
            message_ = "Waiting for previous controller settings";
        } else refresh();
    }

    void refresh() {
        if (!profile_ || work_.valid()) return;
        staged_.reset();
        saved_fields_.clear();
        limits_.reset();
        diagnostic_.clear();
        const auto& config = profile_->config.profile;
        if (config.axis_map.empty() || !profile_->enabled("query.homing") ||
            (!profile_->expected_usb_serial && !profile_->expected_installation_id)) {
            message_ = "Configure axes, homing observation and controller identity first";
            return;
        }
        summary_.clear();
        reviewed_ = {};
        start(std::nullopt);
    }

    // Fixed slots X,Y,Z,A,B,C keep a changed mapping from shifting a value
    // to another axis. Unconfigured slots must be empty.
    void review(std::string_view form) {
        if (!profile_ || !writable_ || work_.valid()) return;
        staged_.reset();
        const auto first = form.find('\n');
        if (first == form.npos || form.substr(0, first) != std::to_string(revision_)) {
            message_ = "Settings changed. Reopen travel limits before saving.";
            return;
        }
        form.remove_prefix(first + 1);
        TravelDraft draft;
        preview_.clear();
        const auto& config = profile_->config.profile;
        for (char axis : std::string_view("xyzabc")) {
            std::string id(1, axis);
            std::array<std::string, 3> row;
            for (auto& value : row) {
                const auto end = form.find('\n');
                if (end == form.npos || end > 18) {
                    message_ = "Invalid travel entry";
                    return;
                }
                value = form.substr(0, end);
                form.remove_prefix(end + 1);
            }
            if (!config.axis_map.count(id)) {
                if (row[0].empty() && row[1].empty() && row[2].empty()) continue;
                message_ = "Axis mapping changed. Reopen travel limits.";
                return;
            }
            const auto& unit = config.units.at(id);
            preview_ += config.axis_map.at(id) + "  " + row[0] + " to " + row[1] + " " + unit +
                "  ·  " + row[2] + " " + unit + "/min\n";
            draft.emplace(id, std::move(row));
        }
        if (!form.empty()) { message_ = "Unexpected travel fields"; return; }
        auto candidate = encode_travel_draft(*profile_, draft);
        if (!candidate.ok) {
            message_ = candidate.error.message;
            return;
        }
        staged_ = std::move(draft);
        message_ = "Review machine coordinates and maximum feeds";
    }

    void commit(std::string_view revision) {
        if (!staged_ || !writable_ || work_.valid() || revision != std::to_string(revision_)) return;
        auto candidate = encode_travel_draft(*profile_, *staged_);
        staged_.reset();
        if (!candidate.ok) { message_ = candidate.error.message; return; }
        start(std::move(candidate.value));
    }

    bool cancel_review() {
        if (!staged_) return false;
        staged_.reset();
        message_ = "Review cancelled. Saved limits unchanged.";
        return true;
    }

    bool poll() {
        if (!work_.valid() || work_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return false;
        if (reload_) {
            work_ = {};
            reload_ = false;
            refresh();
            return true;
        }
        ++revision_;
        reviewed_ = {};
        summary_.clear();
        saved_fields_.clear();
        limits_.reset();
        diagnostic_.clear();
        try {
            auto result = work_.get();
            if (!result.ok) {
                message_ = result.error.message;
                return true;
            }
            reviewed_ = std::move(result.value.revision);
            if (result.value.travel) {
                for (const auto& [id, limits] : result.value.travel->machine_limits) {
                    const auto& profile = profile_->config.profile;
                    const auto& unit = profile.units.at(id);
                    if (!summary_.empty()) summary_ += "\n";
                    const auto low = decimal(*limits.min);
                    const auto high = decimal(*limits.max);
                    const auto feed = decimal(*limits.max_feed_rate);
                    saved_fields_[id + "_min"] = low;
                    saved_fields_[id + "_max"] = high;
                    saved_fields_[id + "_feed"] = feed;
                    summary_ += profile.axis_map.at(id) + "  " + low + " to " + high + " " + unit +
                        "  ·  " + feed + " " + unit + "/min";
                }
                limits_ = std::move(result.value.travel);
                message_ = saving_ ? "Travel limits saved and checked" : "Saved machine limits";
            } else message_ = "No travel limits saved";
            writable_ = true;
        } catch (...) {
            message_ = saving_ ? "Save outcome unknown. Check again." : "Could not read travel limits";
        }
        return true;
    }

    bool expire_position(Clock::time_point now) {
        if (!position_time_ || position_fresh(now)) return false;
        position_time_.reset();
        if (diagnostic_.empty() || diagnostic_ == "Machine position unavailable") return false;
        diagnostic_ = "Machine position unavailable";
        return true;
    }

    bool observe(const MachineSnapshot* snapshot, std::optional<Clock::time_point> observed,
                 Clock::time_point now) {
        position_time_ = snapshot ? observed : std::nullopt;
        if (!position_fresh(now)) snapshot = nullptr;
        const auto next = !limits_ || !profile_ ? std::string{} :
            snapshot ? travel_position_diagnostic(*snapshot, profile_->config.profile, *limits_) :
            std::string("Machine position unavailable");
        if (next == diagnostic_) return false;
        diagnostic_ = next;
        return true;
    }

    bool pending() const { return work_.valid(); }

    JsonValue::Object state() const {
        JsonValue::Object state{{"revision", std::to_string(revision_)}, {"pending", work_.valid()},
                {"reviewing", staged_.has_value()}, {"preview", staged_ ? preview_ : ""},
                {"writable", writable_}, {"message", message_}, {"summary", summary_}, {"saved", saved_fields_}, {"position", diagnostic_}};
        if (profile_) for (const auto& [id, letter] : profile_->config.profile.axis_map)
            state[id] = true;
        return state;
    }
};

} // namespace smoothie_control::linux_host
