#pragma once
#include "content_files.hpp"
#include "settings_store.hpp"

namespace smoothie_control::platform {

// One storage worker owns the last observed on-card document after boot.
// A retry may replace only that exact file, on the same mount. The legacy
// .tmp fallback must still exist unchanged if it supplied the boot values.
class CardSettings {
public:
    static constexpr const char* filename = "config.yaml";

    void remember(std::vector<uint8_t> document, bool fallback, uint64_t generation) {
        original_ = std::move(document);
        fallback_ = fallback;
        generation_ = generation;
    }

    Status save(ContentFiles& files, const std::string& text) {
        if (text.size() > SettingsStore::max_file_bytes)
            return Status::failure("content_too_large", "Settings exceed the boot file limit");
        const ContentPath target{ContentRoot::sd, filename};
        const auto generation = files.generation(target.root);
        if (generation_ && *generation_ != generation)
            return Status::failure("content_volume_changed", "Settings card changed since the last read");

        if (original_ && !fallback_ && original_->size() == text.size() &&
            std::equal(original_->begin(), original_->end(), reinterpret_cast<const uint8_t*>(text.data()))) {
            // An edit may have been included in a previous queued save. A
            // read confirms it is still current without another flash write.
            std::vector<uint8_t> current;
            auto status = files.read(target, SettingsStore::max_file_bytes, current);
            if (!status.ok()) return status;
            if (current != *original_ || files.generation(target.root) != generation)
                return Status::failure("edit_conflict", "Settings file changed");
            return {};
        }

        // Without a readable boot file, allow creation only when neither
        // possible source exists. Never treat a failed read as empty content.
        const auto* previous = original_ ? &*original_ : nullptr;
        std::vector<ContentWriteExpectation> expected{{target, fallback_ ? nullptr : previous}};
        if (!previous || fallback_)
            expected.push_back({{target.root, "config.yaml.tmp"}, previous});
        std::vector<uint8_t> next(text.begin(), text.end());
        auto status = files.write_atomic_if(target, next.data(), next.size(), ChangeOrigin::config, expected, generation);
        if (status.ok()) remember(std::move(next), false, generation);
        return status;
    }

    static bool retryable(const Status& status) {
        return status.code == "content_io_error" || status.code == "storage_io_error" ||
               status.code == "storage_unavailable" || status.code == "storage_read_only" ||
               status.code == "content_root_unavailable";
    }

private:
    std::optional<std::vector<uint8_t>> original_;
    std::optional<uint64_t> generation_;
    bool fallback_ = false;
};
}
