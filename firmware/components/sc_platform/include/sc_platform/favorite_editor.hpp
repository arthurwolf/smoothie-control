#pragma once
#include "base.hpp"
#include <smoothie_control/core.hpp>

namespace smoothie_control::platform {
/** Inert favorite drafts; callers persist only a validated candidate. */
class FavoritePreferenceEditor {
    std::optional<FavoriteEntry> draft_;
    std::optional<Bytes> staged_entry_;
    bool adding_=false;
public:
    Status add(const FavoriteConfiguration&);
    Status select(const FavoriteConfiguration&,const std::string& id);
    Status field(const std::string&,const JsonValue&);
    Result<FavoriteConfiguration> candidate(const FavoriteConfiguration&) const;
    /** Advance coalescing identity only after the host accepts and stages it. */
    Status accept_staged(const FavoriteConfiguration&);
    Result<FavoriteConfiguration> move(const FavoriteConfiguration&,int delta) const;
    Result<FavoriteConfiguration> remove(const FavoriteConfiguration&);
    Result<JsonValue> view(const FavoriteConfiguration&) const;
};
} // namespace smoothie_control::platform
