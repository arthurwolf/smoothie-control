#pragma once
#include "base.hpp"
#include <map>

namespace smoothie_control::platform {
// One immediate retry. A later frame may resume a transient failure after
// cooldown. Invalid content stays rejected until a new package is activated.
class AssetRetry {
    std::map<std::string, uint64_t> blocked_until_;
  public:
    bool allowed(const std::string &key, uint64_t now) const {
        const auto it = blocked_until_.find(key);
        return it == blocked_until_.end() || now >= it->second;
    }
    bool retry(const std::string &key, const Status &status, bool reading, uint64_t now) {
        const bool transient = status.code == "timeout" || status.code == "cancelled" ||
            status.code == "platform_io_error" || status.code == "io_error" ||
            (status.code == "resource_limit" && (reading || status.message == "Asset cache pinned capacity" ||
             status.message == "Raster transient workspace admission"));
        if (!transient) {
            blocked_until_[key] = UINT64_MAX;
            return false;
        }
        if (blocked_until_.emplace(key, 0).second) return true;
        blocked_until_[key] = now + 5000;
        return false;
    }
    void resolved(const std::string &key) { blocked_until_.erase(key); }
    void clear() { blocked_until_.clear(); }
};
}
