#pragma once
#include "base.hpp"
#include <smoothie_control/core.hpp>
#include <set>
namespace smoothie_control::platform {
/** Bounded, inert choices decoded from one immutable package revision.
 * The application owns asynchronous reads and revision freshness; this object
 * never reads storage, publishes settings or executes authored actions. */
class PreferenceTargetCatalogue {
    JsonValue::Array screens_,macros_;
    std::set<std::string> paths_,macro_ids_;
public:
    Status add(const std::string&,const Bytes&,const Limits&,const ComponentRegistry* registry=nullptr);
    bool contains_screen(const std::string& path) const{return paths_.count(path)!=0;}
    bool contains_macro(const std::string& id) const{return macro_ids_.count(id)!=0;}
    JsonValue::Array screens() const{return screens_;}
    JsonValue::Array macros() const{return macros_;}
};
}
