#pragma once

#include "machine_profile.hpp"
#include "pi_record_write.hpp"
#include <future>

namespace smoothie_control::linux_host {

// Both reads and writes complete on the panel thread. Never let a storage
// worker exception tear down machine monitoring or imply successful delivery.
template<class T>
Result<T> take_profile_result(std::future<Result<T>>& task) {
    try {
        return task.get();
    } catch (...) {
        return Result<T>::failure(sc_error("machine_profile_worker_failed",
            "Profile operation failed. Verify saved settings before connecting."));
    }
}

// One instance per panel. A successful load or verified publication advances
// this editor's revision. Other editors must explicitly reload before saving.
class PiProfileStore {
    std::optional<Bytes> reviewed_profile_;
    std::optional<PiRecordDirectory::Identity> reviewed_directory_;
public:
    Result<std::optional<SavedMachineProfile>> read(const std::string& state_dir) {
        using ProfileResult = Result<std::optional<SavedMachineProfile>>;
        reviewed_directory_.reset();
        reviewed_profile_.reset();
        PiRecordDirectory directory(state_dir);
        const auto identity = directory.identity();
        std::optional<Bytes> record;
        if (!identity || !directory.read("machine.yaml", record))
            return ProfileResult::failure(sc_error("machine_profile_unreadable", "Cannot read controller profile safely"));
        if (!record) {
            reviewed_directory_ = identity;
            return ProfileResult::success(std::nullopt);
        }
        auto config = decode_machine_profile(*record);
        if (!config.ok) return ProfileResult::failure(config.error);
        reviewed_directory_ = identity;
        reviewed_profile_ = std::move(record);
        return ProfileResult::success(std::move(config.value));
    }

    // Connect applies only the revision shown after Save. A different card
    // with an identical profile is a separate operator storage context.
    Result<void> verify_saved(const std::string& state_dir) const {
        PiRecordDirectory directory(state_dir);
        std::optional<Bytes> current;
        if (!directory.lock() || !directory.read("machine.yaml", current))
            return Result<void>::failure(sc_error("machine_profile_unreadable", "Cannot verify saved controller settings"));
        if (!reviewed_directory_ || !reviewed_profile_ || current != reviewed_profile_ ||
            directory.identity() != reviewed_directory_ || PiRecordDirectory(state_dir).identity() != reviewed_directory_)
            return Result<void>::failure(sc_error("machine_profile_changed", "Controller settings changed. Reload before connecting."));
        return Result<void>::success();
    }

    Result<SavedMachineProfile> save(const std::string& state_dir, const std::string& document) {
        using ProfileResult = Result<SavedMachineProfile>;
        if (document.size() > 4096)
            return ProfileResult::failure(sc_error("invalid_machine_profile", "Controller profile exceeds 4096 bytes"));
        Bytes bytes(document.begin(), document.end());
        auto candidate = decode_machine_profile(bytes);
        if (!candidate.ok) return candidate;
        PiRecordDirectory directory(state_dir);
        if (!directory.lock())
            return ProfileResult::failure(sc_error("machine_profile_write_failed", "Controller settings are busy or unavailable"));
        std::optional<Bytes> current;
        if (!directory.read("machine.yaml", current))
            return ProfileResult::failure(sc_error("machine_profile_unreadable", "Cannot read controller profile safely"));
        if (!reviewed_directory_ || directory.identity() != reviewed_directory_ || current != reviewed_profile_)
            return ProfileResult::failure(sc_error("machine_profile_changed", "Controller profile changed. Reload before saving."));
        const auto& saved = candidate.value;
        if (current && saved.expected_usb_serial &&
            (saved.enabled("job.pause") || saved.enabled("job.cancel") || saved.enabled("stop"))) {
            const auto prior = decode_machine_profile(*current);
            if (!prior.ok) return ProfileResult::failure(prior.error);
            if (prior.value.config.profile.firmware_version != saved.config.profile.firmware_version)
                return ProfileResult::failure(sc_error("controller_permissions_changed",
                    "Save the changed firmware version with Pause, Cancel and Stop disabled first."));
            if (prior.value.expected_usb_serial &&
                prior.value.expected_usb_serial != candidate.value.expected_usb_serial)
                return ProfileResult::failure(sc_error("controller_permissions_changed",
                    "Save the new USB serial with Pause, Cancel and Stop disabled first."));
        }
        const auto status = publish_pi_record(directory.fd(), "machine.yaml", bytes);
        if (status == Publication::failed)
            return ProfileResult::failure(sc_error("machine_profile_write_failed", "Could not save controller profile"));
        if (!directory.read("machine.yaml", current) || current != bytes ||
            PiRecordDirectory(state_dir).identity() != reviewed_directory_) {
            reviewed_directory_.reset();
            return ProfileResult::failure(sc_error("machine_profile_unreadable", "Controller profile written but readback failed"));
        }
        reviewed_profile_ = std::move(current);
        if (status == Publication::uncertain)
            return ProfileResult::failure(sc_error("machine_profile_durability_unknown", "Controller profile was written, but its durability is unknown"));
        return candidate;
    }
};
} // namespace smoothie_control::linux_host
