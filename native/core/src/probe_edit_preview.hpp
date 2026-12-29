#pragma once
#include "probe_preview.hpp"
#include "probe_records.hpp"

namespace smoothie_control::detail {
// The editor compiles a single page without running entry actions. Infer
// nominal geometry from its canonical path, never from another open page.
// Only the live Review page can use the controller's contact history.
inline void project_probe_edit(const std::string& path, const MachineSnapshot& machine, BindingSnapshot& snapshot){
 constexpr std::string_view folder="shared/machine-v1/probing/";
 if(path.compare(0,folder.size(),folder)!=0)return;
 const auto file=path.substr(folder.size());
 if(file=="history.yaml"){
  const auto* settings=object(snapshot.settings);
  snapshot.screen["records"]=probe_records::page(machine.probe_history?&*machine.probe_history:nullptr,
      snapshot.screen,settings?field(*settings,"probe_archive"):nullptr);
  return;
 }
 if(file=="review.yaml"){
  if(!machine.probing)return;
  const auto* spec=probe::find(machine.probing->routine);
  if(!spec)return;
  snapshot.session["probe_routine"]=machine.probing->routine;
  snapshot.screen["preview"]=probe_preview::observed(*spec,snapshot.session,*machine.probing);
  // A standalone editor has no access to the operator's draft. Never
  // label catalogue defaults as the reviewed motion parameters.
  snapshot.screen["probe_summary"]=std::string(spec->title);
  return;
 }
 for(const auto& item:probe::catalogue){
  const std::string key(item.key);
  if(file!=key+".yaml"&&(!item.geometry_first||file!=key+"_geometry.yaml"))continue;
  snapshot.session["probe_routine"]=key;
  snapshot.screen["preview"]=probe_preview::nominal(item,snapshot.session);
  return;
 }
}
}
