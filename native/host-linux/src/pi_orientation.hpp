#pragma once
#include "pi_settings_record.hpp"
#include <chrono>
#include <future>
#include <thread>

namespace smoothie_control::linux_host {

// A half-turn preserves the layout and resolution. A preview is never written
// until a separate input arrives on the rotated screen.
class PiOrientation {
public:
    using Saved = std::pair<Publication, PiSettingsRecord>;
    using Clock = std::chrono::steady_clock;
    explicit PiOrientation(std::string directory) : directory_(std::move(directory)) {
        valid_ = record_.load(directory_);
        if (record_.bytes()) {
            const std::string text(record_.bytes()->begin(), record_.bytes()->end());
            saved_ = text == "v1:180\n";
            valid_ = saved_ || text == "v1:0\n";
        }
        if (!valid_) message_ = "Cannot read orientation. Existing settings preserved.";
    }

    bool rotated() const { return saved_ != (preview_.has_value() || pending()); }
    bool pending() const { return write_.valid(); }
    bool reviewing() const { return preview_.has_value(); }

    bool cancel() {
        if (!preview_) return false;
        preview_.reset();
        message_ = "Previous orientation restored.";
        return true;
    }

    void request(const std::string& action, Clock::time_point activation, Clock::time_point now, bool allowed) {
        if (!valid_ || pending()) return;
        if (action == "pi_orientation.cancel") {
            if (cancel()) message_ = "Reverted by operator.";
            return;
        }
        if (!allowed) {
            cancel();
            message_ = "Disconnect the controller before rotating.";
            return;
        }
        if (action == "pi_orientation.preview" && !preview_) {
            preview_ = now;
            message_ = "Keep within 15 seconds or the display will revert.";
            return;
        }
        if (action != "pi_orientation.keep" || !preview_) return;
        if (activation < *preview_ + std::chrono::seconds(1) || activation > now ||
            now >= *preview_ + std::chrono::seconds(15)) {
            cancel();
            return;
        }
        preview_.reset();
        try {
            std::packaged_task<Saved()> save([record = record_, path = directory_, next = !saved_]() mutable {
                auto result = record.save(path, next ? "v1:180\n" : "v1:0\n");
                return Saved{result, std::move(record)};
            });
            auto receipt = save.get_future();
            std::thread(std::move(save)).detach();
            write_ = std::move(receipt);
            message_ = "Saving orientation…";
        } catch (const std::system_error&) {
            message_ = "Save unavailable. Previous orientation restored.";
        }
    }

    bool update(Clock::time_point now, bool allowed) {
        if (preview_ && (!allowed || now < *preview_ || now >= *preview_ + std::chrono::seconds(15)))
            return cancel();
        if (!pending() || write_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
        Publication result = Publication::uncertain;
        try {
            auto receipt = write_.get();
            result = receipt.first;
            record_ = std::move(receipt.second);
        } catch (...) {
            result = Publication::uncertain;
        }
        if (result == Publication::durable) {
            saved_ = !saved_;
            message_ = "Orientation saved.";
        } else if (result == Publication::uncertain) {
            valid_ = false;
            message_ = "Save unconfirmed. Check orientation after restart.";
        } else {
            message_ = "Could not save. Previous orientation restored.";
        }
        return true;
    }

    JsonValue state() const {
        return JsonValue::Object{{"rotated", rotated()}, {"review", reviewing()}, {"pending", pending()},
                                 {"valid", valid_}, {"message", message_}};
    }
private:
    std::string directory_, message_;
    PiSettingsRecord record_{32, "pi-orientation"};
    bool valid_ = false, saved_ = false;
    std::optional<Clock::time_point> preview_;
    std::future<Saved> write_;
};
}
