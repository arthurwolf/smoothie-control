#pragma once
#include <smoothie_control/contracts.hpp>
#include <smoothie_control/core.hpp>  // normalize_content_path
#include <cstddef>
#include <string>

namespace smoothie_control::platform {
// Single-owner path fragments; storage still performs its FAT-specific checks.
class ImportPathAssembly {
public:
    bool begin(std::size_t length) {
        if (active_ || !length || length > 512) return false;
        bytes_.clear();
        expected_ = length;
        active_ = true;
        return true;
    }
    bool append(std::size_t offset, const std::string& fragment) {
        if (!active_ || offset != bytes_.size() || fragment.empty() || fragment.size() > expected_ - bytes_.size())
            return false;
        bytes_.append(fragment);
        return true;
    }
    bool active() const { return active_; }
    bool complete() const { return active_ && bytes_.size() == expected_; }
    bool finish(std::string& result) {
        if (!active_ || bytes_.size() != expected_) return false;
        const auto normalized = normalize_content_path(bytes_);
        active_ = false;
        if (!normalized.ok) return false;
        result = normalized.value;
        return true;
    }
private:
    std::string bytes_;
    std::size_t expected_ = 0;
    bool active_ = false;
};
}
