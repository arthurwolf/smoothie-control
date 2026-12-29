#include "internal/service.hpp"
#include <cmath>
#include <smoothie_control/probe.hpp>
namespace smoothie_control::machine_detail {
bool valid_key(const RequestKey& key){return key.session_id!=0&&key.request_id!=0;}
bool same_key(const RequestKey& a,const RequestKey& b){return a.session_id==b.session_id&&a.request_id==b.request_id;}
Result<void> validate_request(const MachineRequest& request){
 const auto& origin=request.origin;const auto& intent=request.intent;using K=MachineIntent::Kind;
 if(origin.session_id==0||request.grant_ref.session_id!=origin.session_id||request.grant_ref.token.empty()||request.grant_ref.token.size()>1024)return Result<void>::failure(error("permission_denied","Invalid bounded host identity"));
 if((origin.node_id&&origin.node_id->size()>128)||(origin.plugin_id&&origin.plugin_id->size()>128)||(origin.screen_instance_id&&*origin.screen_instance_id==0))return Result<void>::failure(error("malformed_request","Host origin exceeds bounds"));
 if(intent.kind==K::probe_cycle){
  if(origin.service!=Origin::Service::core||origin.plugin_id||!origin.screen_instance_id||!origin.node_id||
     *origin.node_id!="probe_"+intent.target)
   return Result<void>::failure(error("permission_denied","Probe commands require panel activation"));
  if(!intent.selection||!intent.selection->session||(!probe::find(intent.selection->routine)&&
     !(intent.selection->routine=="fit_probe"&&intent.selection->values.empty()&&intent.selection->options.empty()&&
       (intent.target=="review"||intent.target=="start"||intent.target=="discard")))||
     intent.selection->values.size()>40||intent.selection->options.size()>12||
     (intent.target!="review"&&intent.target!="start"&&intent.target!="apply"&&intent.target!="discard"&&intent.target!="reconcile")||
     (intent.target=="review")!=(intent.selection->run==0))
   return Result<void>::failure(error("malformed_request","Invalid probe selection"));
  for(const auto& item:intent.selection->values)if(item.first.size()>32||!std::isfinite(item.second)||std::abs(item.second)>10000)
   return Result<void>::failure(error("malformed_request","Invalid probe dimension"));
  for(const auto& item:intent.selection->options)if(item.first.size()>32)
   return Result<void>::failure(error("malformed_request","Invalid probe technique"));
 }
 if((intent.kind==K::job_move||intent.kind==K::job_delete)&&origin.service==Origin::Service::plugin)
  return Result<void>::failure(error("permission_denied","Plugins cannot edit SD programs"));
 if(intent.kind==K::home){if(intent.axes.size()>6)return Result<void>::failure(error("invalid_axis","Home axes exceed bounds"));for(const auto& axis:intent.axes)if(axis.size()>64)return Result<void>::failure(error("invalid_axis","Home axis exceeds bound"));}
 if(intent.kind==K::set_override&&intent.target!="feed"&&intent.target!="speed"&&intent.target!="flow")return Result<void>::failure(error("malformed_request","Override target malformed"));
 if(intent.kind==K::set_work_offset){if(intent.zero_axes.size()>3)return Result<void>::failure(error("malformed_request","Work offset axes exceed bounds"));for(const auto& axis:intent.zero_axes)if(axis.size()>64)return Result<void>::failure(error("malformed_request","Work offset axis exceeds bound"));}
 if((intent.kind==K::jog||intent.kind==K::probe_search||intent.kind==K::set_babystep)&&intent.axis.size()>64)return Result<void>::failure(error("invalid_axis","Jog axis exceeds bound"));
 if(intent.kind==K::move_absolute_xy){
  const auto& target=intent.absolute_target;
  if(!target||target->session_id==0||target->work_offset<1||target->work_offset>9||
     !std::isfinite(target->x)||!std::isfinite(target->y)||!std::isfinite(target->origin_x)||!std::isfinite(target->origin_y)||
     !std::isfinite(intent.feed_rate)||intent.feed_rate<=0)
   return Result<void>::failure(error("malformed_request","Invalid absolute XY target, coordinate context or feed rate"));
 }
 if(intent.kind==K::set_output&&(intent.output_id.size()>64||intent.unit.size()>32))return Result<void>::failure(error("malformed_request","Output identity exceeds bounds"));
 if((intent.kind==K::job_move&&intent.target.size()>124)||(intent.kind==K::query&&intent.query_kind.size()>64)||(intent.kind==K::console_command&&intent.text.size()>127)||((intent.kind==K::job_move||intent.kind==K::job_delete||intent.kind==K::job_select||intent.kind==K::job_start||intent.kind==K::job_cancel)&&intent.path.size()>124))return Result<void>::failure(error("malformed_request","Intent text exceeds bounds"));
 return Result<void>::success();
}
// Only fixed captions are safe to include in operator diagnostics.
static const char* operation_name(MachineIntent::Kind kind){
 using K=MachineIntent::Kind;
 switch(kind){
  case K::connect:return "Connection";
  case K::disconnect:return "Disconnect";
  case K::refresh_status:return "Status refresh";
  case K::query:return "Controller query";
  case K::home:return "Reference axes";
  case K::jog:return "Jog";
  case K::probe_cycle:return "Probe cycle";
  case K::probe_search:return "Probe search";
  case K::move_absolute_xy:return "XY move";
  case K::set_output:return "Output change";
  case K::job_list:return "File listing";
  case K::job_move:return "Move file";
  case K::job_delete:return "Delete file";
  case K::job_select:return "File selection";
  case K::job_start:return "Start";
  case K::job_pause:return "Pause";
  case K::job_resume:return "Resume";
  case K::job_cancel:return "Cancel job";
  case K::stop:return "Stop";
  case K::console_command:return "Console command";
  case K::unlock:return "Unlock controller";
  case K::set_override:return "Override";
  case K::set_babystep:return "Live Z adjustment";
  case K::set_z_offset:return "Home Z offset";
  case K::set_tool:return "Tool selection";
  case K::set_work_offset:return "Work offset";
 }
 return "Operation";
}
Result<void> authorize(const MachineConfig& config,const MachineRequest& request,std::uint64_t now){
 if(!valid_key(request.key)||!config.authorization_port||request.grant_ref.token.empty()||request.origin.session_id!=request.grant_ref.session_id)return Result<void>::failure(error("permission_denied","Missing or mismatched host authority"));
#if defined(__cpp_exceptions)
 try {
#endif
 const auto decision=config.authorization_port->authorize(request.grant_ref,request.origin,request.intent,now);
 if(!decision.ok)return Result<void>::failure(error(decision.error.code,"Host authority rejected request"));
 if(!decision.value.allowed)return Result<void>::failure(error("permission_denied",std::string(operation_name(request.intent.kind))+" denied. Check host permissions for this connection."));
 if(decision.value.expires_at&&(*decision.value.expires_at>9007199254740991ULL||*decision.value.expires_at<=now))return Result<void>::failure(error("authorization_expired","Host authority expired"));
 return Result<void>::success();
#if defined(__cpp_exceptions)
 }catch(...){return Result<void>::failure(error("permission_denied","Host authority boundary failed"));}
#endif
}
}
