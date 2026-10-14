#include "internal.hpp"
#include <algorithm>
namespace smoothie_control::plugins {
bool valid_capabilities(const std::vector<std::string>& capabilities){static const std::set<std::string> registry={"scene","navigation","dialogs","state","assets","sound","machine.observe","machine.movement","machine.homing","machine.output","machine.console","machine.job","machine.connection"};if(capabilities.size()>32)return false;std::set<std::string> seen;for(const auto& c:capabilities)if(!registry.count(c)||!seen.insert(c).second)return false;return true;}
bool valid_grants(const PluginCapabilitySnapshot& grants){return valid_capabilities(grants.declared)&&valid_capabilities(grants.host)&&valid_capabilities(grants.user)&&valid_capabilities(grants.machine);}
Result<void> authorize(const GuestRequest& request,const PluginCapabilitySnapshot& grants){
 if(!grants.active)return Result<void>::failure(sc_error("permission_denied","Plugin session inactive"));
 if(request.operation=="lifecycle.finish")return Result<void>::success();
 std::string capability;
 const std::map<std::string,std::string> families={{"scene.present","scene"},{"navigation.request","navigation"},{"dialog.open","dialogs"},{"dialog.close","dialogs"},{"state.get","state"},{"state.set","state"},{"asset.read","assets"},{"sound.play","sound"}};
 auto family=families.find(request.operation);if(family!=families.end())capability=family->second;
 else if(request.operation=="machine.request"){
  const auto* intent=field(request.payload,"intent");auto kind=intent?text(field(*intent,"kind")):std::nullopt;
  if(kind=="jog")capability="machine.movement";else if(kind=="home")capability="machine.homing";else if(kind=="set_output")capability="machine.output";else if(kind=="console_command")capability="machine.console";else if(kind=="connect"||kind=="disconnect")capability="machine.connection";else if(kind=="job_select"||kind=="job_start"||kind=="job_pause"||kind=="job_resume"||kind=="job_cancel"||kind=="stop")capability="machine.job";else capability="machine.observe";
 }
 if(capability.empty())return Result<void>::failure(sc_error("unsupported_operation","Unknown operation"));
 for(const auto* source:{&grants.declared,&grants.host,&grants.user,&grants.machine})if(std::find(source->begin(),source->end(),capability)==source->end())return Result<void>::failure(sc_error("permission_denied","Plugin capability denied: "+capability));
 return Result<void>::success();
}
}
