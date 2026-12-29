#pragma once
#include "base.hpp"
#include <smoothie_control/core.hpp>
#include <set>
namespace smoothie_control::platform {
/** Bounded, inert choices decoded from one immutable package revision.
 * The application owns asynchronous reads and revision freshness; this object
 * never reads storage, publishes settings or executes authored actions. */
class PreferenceTargetCatalogue {
    struct Choice {
        std::string path;
        JsonValue row;
        JsonValue::Array macros;
    };
    static constexpr size_t kScreenLimit = 256;
    static constexpr size_t kMacroLimit = 128;
    JsonValue::Array screens_,macros_;
    std::set<std::string> paths_,macro_ids_;
public:
    // The storage worker decodes just one group. Only the scheduler merges
    // valid choices, after checking the group belongs to the active package.
    class Batch {
        friend class PreferenceTargetCatalogue;
        std::vector<Choice> choices_;
    public:
        Status add(const std::string&, const Bytes&, const Limits&, const ComponentRegistry* registry = nullptr);
    };
    bool append(Batch&& batch);
    bool full() const { return screens_.size() == kScreenLimit; }
    Status add(const std::string&,const Bytes&,const Limits&,const ComponentRegistry* registry=nullptr);
    bool contains_screen(const std::string& path) const{return paths_.count(path)!=0;}
    bool contains_macro(const std::string& id) const{return macro_ids_.count(id)!=0;}
    JsonValue::Array screens() const{return screens_;}
    JsonValue::Array macros() const{return macros_;}
};
}
