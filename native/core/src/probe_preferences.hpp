#pragma once
#include "internal.hpp"
#include <smoothie_control/probe_settings.hpp>

namespace smoothie_control::detail::probe_preferences {
inline const Object* child(const Object* parent,const std::string& key){
 const auto* v=parent?field(*parent,key):nullptr;
 return v?object(*v):nullptr;
}
inline const Object* root(const JsonValue& settings){return child(object(settings),"probe");}
inline std::string owner(const JsonValue& settings){
 const auto* p=root(settings);
 return p?string(field(*p,"owner")):"";
}
using probe_settings::valid;
inline Object read(const Object& session,const std::string& routine){
 Object values;
 const auto prefix="p_"+routine+"_";
 for(const auto& [key,v]:session)if(key.compare(0,prefix.size(),prefix)==0){
  const auto name=key.substr(prefix.size());
  if(valid(name,v))values.emplace(name,v);
 }
 return values;
}
// Loading a profile never creates a command, restores a run or selects a tool.
inline void restore(Object& session,const JsonValue& settings,const std::string& routine){
 if(!probe::find(routine))return;
 const auto* values=child(child(root(settings),"values"),"p_"+routine);
 if(!values||values->size()>12)return;
 for(const auto& [name,v]:*values)if(!valid(name,v))return;
 for(const auto& [name,v]:*values)session["p_"+routine+"_"+name]=v;
}
inline void clear(Object& session,const std::string& routine){
 const auto prefix="p_"+routine+"_";
 for(const auto& [name,v]:read(session,routine))session.erase(prefix+name);
}
}
