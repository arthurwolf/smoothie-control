#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace smoothie_control::platform {
// Disposable cache files only. Call while the SD volume is mounted, exclusively
// owned by firmware, and protected by the same lock as all other volume access.
// Callers must verify each returned envelope before using it. No existing file
// is ever overwritten or removed, including corrupt and interrupted writes.
// The ownership token is a public identifier derived from a private device key
// durably stored outside SD. Never place the private authentication key here.
class ScreenCacheFiles {
public:
    static constexpr std::size_t candidates = 16;
    static constexpr std::size_t max_entry_bytes = 512 * 1024;
    ScreenCacheFiles(std::string root, std::string owner_token, std::size_t entry_budget)
        : root_(std::move(root)), owner_token_(std::move(owner_token)),
          entry_budget_(entry_budget < max_entry_bytes ? entry_budget : max_entry_bytes) {}
    ScreenCacheFiles(std::string root, std::string owner_token, std::size_t entry_budget,
                     std::function<bool(const std::string &)> hide)
        : root_(std::move(root)), owner_token_(std::move(owner_token)),
          entry_budget_(entry_budget < max_entry_bytes ? entry_budget : max_entry_bytes), hide_(std::move(hide)) {}
    bool read(const std::string &key, std::size_t candidate, std::vector<uint8_t> &out) const;
    bool write(const std::string &key, const std::vector<uint8_t> &bytes) const;
private:
    std::string root_, owner_token_;
    std::size_t entry_budget_;
    std::function<bool(const std::string &)> hide_;
};
}
