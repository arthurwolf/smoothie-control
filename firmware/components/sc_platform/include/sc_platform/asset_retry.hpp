#pragma once
#include "base.hpp"
#include <map>

namespace smoothie_control::platform {
// One immediate retry. A later frame may resume a transient failure after
// cooldown. Retain at most two frames of distinct failures. A package
// switch or asset edit lets the panel try a replacement immediately.
class AssetRetry {
    struct Failure { uint64_t until, order; };
    static constexpr size_t kLimit = 128;
    std::map<std::string, Failure> failures_;
    uint64_t sequence_ = 0;
  public:
    bool allowed(const std::string &key, uint64_t now) const {
        const auto it = failures_.find(key);
        return it == failures_.end() || now >= it->second.until;
    }
    bool retry(const std::string &key, const Status &status, bool reading, uint64_t now) {
        const bool transient = status.code == "timeout" || status.code == "cancelled" ||
            status.code == "platform_io_error" || status.code == "io_error" ||
            status.code == "content_io_error" || status.code == "storage_unavailable" ||
            (status.code == "resource_limit" && (reading || status.message == "Asset cache pinned capacity" ||
             status.message == "Raster transient workspace admission"));
        auto found = failures_.find(key);
        if (found != failures_.end()) {
            found->second = {transient ? now + 5000 : UINT64_MAX, ++sequence_};
            return false;
        }
        if (failures_.size() == kLimit) {
            const auto oldest = std::min_element(failures_.begin(), failures_.end(),
                [](const auto& a, const auto& b) { return a.second.order < b.second.order; });
            failures_.erase(oldest);
        }
        failures_.emplace(key, Failure{transient ? uint64_t{0} : UINT64_MAX, ++sequence_});
        return transient;
    }
    void resolved(const std::string &key) { failures_.erase(key); }
    bool empty() const { return failures_.empty(); }
    void clear() { failures_.clear(); }
};
}
