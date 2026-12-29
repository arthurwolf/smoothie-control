#pragma once
#include "pi_record_write.hpp"

namespace smoothie_control::linux_host {

class PiSettingsRecord {
    std::size_t maximum_;
    std::string name_;
    std::optional<Bytes> reviewed_;
    // Do not keep a mount open while the operator edits a setting.
    std::optional<PiRecordDirectory::Identity> reviewed_directory_;
public:
    explicit PiSettingsRecord(std::size_t maximum, std::string name = "config.yaml")
        : maximum_(maximum), name_(std::move(name)) {}

    bool load(const std::string& path) {
        reviewed_.reset();
        reviewed_directory_.reset();
        PiRecordDirectory directory(path);
        if (!name_.empty() && name_.front() != '.' &&
            name_.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-_.") == std::string::npos &&
            directory.read(name_.c_str(), reviewed_, maximum_, true))
            reviewed_directory_ = directory.identity();
        if (!reviewed_directory_) reviewed_.reset();
        return reviewed_directory_.has_value();
    }

    const std::optional<Bytes>& bytes() const { return reviewed_; }

    Publication save(const std::string& path, const std::string& document) {
        if (!reviewed_directory_ || document.size() > maximum_) return Publication::failed;
        PiRecordDirectory directory(path);
        std::optional<Bytes> current;
        if (directory.identity() != reviewed_directory_ || !directory.lock() ||
            !directory.read(name_.c_str(), current, maximum_, true) ||
            current != reviewed_) return Publication::failed;
        const Bytes bytes(document.begin(), document.end());
        const auto result = publish_pi_record(directory.fd(), name_, bytes);
        if (result == Publication::failed) return result;
        if (!directory.read(name_.c_str(), current, maximum_, true) || current != bytes ||
            PiRecordDirectory(path).identity() != reviewed_directory_) {
            reviewed_directory_.reset();
            reviewed_.reset();
            return Publication::uncertain;
        }
        reviewed_ = std::move(current);
        return result;
    }
};

} // namespace smoothie_control::linux_host
