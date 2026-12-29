#pragma once

#include "pi_record_write.hpp"
#include <fstream>

namespace smoothie_control::linux_host {

// The record only identifies an unresolved request. It cannot authorize or
// reconstruct one. Keep the directory locked until the worker stops writing.
class PiProgramRecord {
    static constexpr auto name = "program-request";
    std::string path_;
    PiRecordDirectory directory_;
    bool current_directory() const {
        const auto opened = directory_.identity();
        return opened && opened == PiRecordDirectory(path_).identity();
    }
    std::string pending_;

    static bool valid(const std::string& value) {
        const auto first = value.find(' ');
        if (first != 6 || (value.substr(0, first) != "select" && value.substr(0, first) != "upload") ||
            value.size() != 109 || value[71] != ' ' || value.back() != '\n') return false;
        if (value.substr(7, 64).find_first_not_of("0123456789abcdef") != std::string::npos) return false;
        const auto nonce = value.substr(72, 36);
        for (std::size_t i = 0; i < nonce.size(); ++i) {
            const bool dash = i == 8 || i == 13 || i == 18 || i == 23;
            if (dash ? nonce[i] != '-' : !((nonce[i] >= '0' && nonce[i] <= '9') ||
                                            (nonce[i] >= 'a' && nonce[i] <= 'f'))) return false;
        }
        return true;
    }

    bool publish(const std::string& value) {
        const Bytes bytes(value.begin(), value.end());
        std::optional<Bytes> readback;
        return current_directory() && publish_pi_record(directory_.fd(), name, bytes) == Publication::durable &&
            directory_.read(name, readback) && readback == bytes && current_directory();
    }

public:
    explicit PiProgramRecord(const std::string& path) : path_(path), directory_(path) {}

    // Empty means no outstanding request. An invalid record blocks new writes.
    std::string read() const {
        std::optional<Bytes> bytes;
        if (!current_directory() || !directory_.read(name, bytes)) return "invalid";
        if (!bytes) return {};
        const std::string value(bytes->begin(), bytes->end());
        if (value == "clear\n") return {};
        if (value.compare(0, 8, "checked ") == 0 && valid(value.substr(8))) return {};
        return valid(value) ? value : "invalid";
    }

    bool begin(bool selecting, const std::string& digest) {
        if (!directory_.lock() || !read().empty()) return false;
        std::ifstream source("/proc/sys/kernel/random/uuid");
        std::string nonce;
        if (!(source >> nonce)) return false;
        const auto request = std::string(selecting ? "select " : "upload ") + digest + " " + nonce + "\n";
        if (!valid(request) || !publish(request)) return false;
        pending_ = request;
        return true;
    }

    bool pending_current() const {
        return !pending_.empty() && read() == pending_;
    }

    bool finish() {
        return pending_current() && publish("clear\n");
    }

    // An operator inspection is distinct from a controller acknowledgement.
    bool inspected(const std::string& reviewed) {
        return valid(reviewed) && directory_.lock() && read() == reviewed && publish("checked " + reviewed);
    }

    std::string inspect_or_refresh(const std::string& reviewed) {
        if (inspected(reviewed)) return {};
        // A failed directory sync can leave a visible "checked" record.
        // A missing file also reads as empty. Neither confirms this edit.
        auto current = read();
        return current.empty() ? "invalid" : current;
    }

    static JsonValue status(const std::string& value) {
        if (value.empty()) return JsonValue::Object{};
        if (!valid(value)) return JsonValue::Object{{"blocked", true},
            {"message", "Cannot read the Pi program request record. Check storage."}};
        const auto kind = value[0] == 's' ? "selection" : "upload";
        return JsonValue::Object{{"blocked", true}, {"can_check", true},
            {"message", std::string("Unconfirmed ") + kind + " (SHA-256 " + value.substr(7, 12) +
                "…). Check the controller file and playback state before another request."}};
    }
};

} // namespace smoothie_control::linux_host
