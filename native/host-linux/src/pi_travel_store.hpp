#pragma once

#include "pi_record_write.hpp"
#include "pi_travel.hpp"
#include "internal.hpp"
#include <sys/file.h>
#include <sys/stat.h>

namespace smoothie_control::linux_host {

// A missing travel file is also a reviewed state, tied to one directory.
struct TravelRevision {
    PiRecordDirectory::Identity directory{};
    std::optional<Bytes> document;
    std::string filename;
};

struct TravelRecord {
    TravelRevision revision;
    std::optional<PiTravel> travel;
};

class TravelStore {
    using Outcome = Result<TravelRecord>;
    // Keep unversioned settings intact when a firmware pin is added or changed.
    static std::string record_name(const SavedMachineProfile& saved) {
        const auto& profile = saved.config.profile;
        if (!profile.firmware_version) return "travel.yaml";
        std::string key = profile.firmware_generation == MachineProfile::Generation::v1 ? "v1" : "v2";
        key += saved.expected_usb_serial ? "\nusb:" + *saved.expected_usb_serial :
                                           "\ninstallation:" + saved.expected_installation_id.value_or("");
        key += "\n" + *profile.firmware_version;
        for (const auto& axis : profile.axis_map) key += "\n" + axis.first + ":" + axis.second;
        return "travel-" + detail::sha256(Bytes(key.begin(), key.end())) + ".yaml";
    }
    PiRecordDirectory directory_;

    explicit TravelStore(const std::string& path) : directory_(path) {}

    Outcome read_at(const SavedMachineProfile& profile) const {
        std::optional<Bytes> bytes;
        const auto identity = directory_.identity();
        const auto filename = record_name(profile);
        if (!identity || !directory_.read(filename.c_str(), bytes))
            return Outcome::failure(sc_error("travel_unreadable", "Cannot read travel settings safely"));
        if (!bytes) return Outcome::success(TravelRecord{{*identity, {}, filename}, {}});
        auto travel = decode_pi_travel(*bytes, profile);
        if (!travel.ok) return Outcome::failure(travel.error);
        return Outcome::success(TravelRecord{{*identity, std::move(bytes), filename}, std::move(travel.value)});
    }

public:
    static Outcome read(const std::string& path, const SavedMachineProfile& profile) {
        return TravelStore(path).read_at(profile);
    }

    static Outcome save(const std::string& path, const SavedMachineProfile& profile,
                     const TravelRevision& reviewed, const Bytes& candidate) {
        const auto validated = decode_pi_travel(candidate, profile);
        if (!validated.ok) return Outcome::failure(validated.error);
        TravelStore store(path);
        if (!store.directory_.lock())
            return Outcome::failure(sc_error("travel_lock_failed", "Cannot lock travel settings for writing"));
        const auto current = store.read_at(profile);
        if (!current.ok) return Outcome::failure(current.error);
        if (current.value.revision.filename != reviewed.filename ||
            current.value.revision.directory != reviewed.directory ||
            current.value.revision.document != reviewed.document)
            return Outcome::failure(sc_error("travel_changed", "Review the changed travel limits before saving"));
        const auto status = publish_pi_record(store.directory_.fd(), current.value.revision.filename, candidate);
        if (status == Publication::failed)
            return Outcome::failure(sc_error("travel_save_failed", "Could not save travel limits"));
        if (status == Publication::uncertain)
            return Outcome::failure(sc_error("travel_uncertain", "Travel limits written but durability is unknown"));
        auto verified = store.read_at(profile);
        if (!verified.ok || !verified.value.travel || verified.value.revision.document != candidate ||
            PiRecordDirectory(path).identity() != reviewed.directory)
            return Outcome::failure(sc_error("travel_verify_failed", "Travel limits written but readback failed"));
        return verified;
    }
};

} // namespace smoothie_control::linux_host
