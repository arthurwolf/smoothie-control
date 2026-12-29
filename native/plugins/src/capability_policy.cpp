#include "capability_tables.hpp"
#include "internal.hpp"
#include <algorithm>
namespace smoothie_control::plugins {
bool valid_capabilities(const std::vector<std::string>& capabilities){if(capabilities.size()>32)return false;std::set<std::string> seen;for(const auto& c:capabilities)if(!registry.count(c)||!seen.insert(c).second)return false;return true;}
bool valid_grants(const PluginCapabilitySnapshot& grants){return valid_capabilities(grants.declared)&&valid_capabilities(grants.host)&&valid_capabilities(grants.user)&&valid_capabilities(grants.machine);}
Result<void> authorize(const GuestRequest& request,const PluginCapabilitySnapshot& grants){
 if(!grants.active)return Result<void>::failure(sc_error("permission_denied","Plugin session inactive"));
 if(request.operation=="lifecycle.finish")return Result<void>::success();
 std::string capability;
 auto family=families.find(request.operation);if(family!=families.end())capability=family->second;
 else if(request.operation=="machine.request"){
  const auto* intent=field(request.payload,"intent");auto kind=intent?text(field(*intent,"kind")):std::nullopt;
  if(kind){
   const auto grant=machine_grants.find(*kind);
   if(grant!=machine_grants.end())capability=grant->second;
  }

 }
 if(capability.empty())return Result<void>::failure(sc_error("unsupported_operation","Unknown operation"));
 for(const auto* source:{&grants.declared,&grants.host,&grants.user,&grants.machine})if(std::find(source->begin(),source->end(),capability)==source->end())return Result<void>::failure(sc_error("permission_denied","Plugin capability denied: "+capability));
 return Result<void>::success();
}
}
