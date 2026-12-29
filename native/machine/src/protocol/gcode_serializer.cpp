#include "internal/service.hpp"
#include <algorithm>
#include <cmath>
#include <regex>
namespace smoothie_control::machine_detail {
namespace {
std::string operation_kind(const MachineIntent& intent){using K=MachineIntent::Kind;switch(intent.kind){case K::query:return intent.query_kind;case K::home:return "home";case K::probe_search:return "probe_search";case K::jog:return "jog";case K::move_absolute_xy:return "move_absolute_xy";case K::set_output:return "set_output";case K::job_list:return "job_list";case K::job_delete:return "job_delete";case K::job_move:return "job_move";case K::job_select:return "job_select";case K::job_start:return "job_start";case K::job_pause:return "job_pause";case K::job_resume:return "job_resume";case K::job_cancel:return "job_cancel";case K::stop:return "stop";case K::set_override:return "set_override";case K::set_babystep:return "set_babystep";case K::set_z_offset:return "set_z_offset";case K::set_tool:return "set_tool";case K::set_work_offset:return "set_work_offset";case K::console_command:return "console_command";case K::unlock:return "unlock";default:return "";}}
bool idle_without_file(const MachineSnapshot& s){return s.machine_state=="Idle"&&s.timestamp!=0&&s.job.state!="running"&&s.job.state!="starting"&&s.job.state!="pause_requested"&&s.job.state!="resume_requested"&&s.job.state!="cancelling"&&s.job.state!="suspended"&&s.job.state!="paused";}
bool complete_travel(const MachineProfile& profile,const std::string& id){
 const auto it=profile.axis_limits.find(id);
 if(it==profile.axis_limits.end())return false;
 const auto& limits=it->second;
 return limits.min&&limits.max&&limits.max_feed_rate&&std::isfinite(*limits.min)&&
        std::isfinite(*limits.max)&&*limits.min<*limits.max&&
        std::isfinite(*limits.max_feed_rate)&&*limits.max_feed_rate>0;
}
bool referenced(const MachineSnapshot& snapshot,const std::string& id){
 const auto it=snapshot.homed.find(id);
 return it!=snapshot.homed.end()&&it->second=="known_homed";
}
Result<std::vector<WireCommand>> reject(const std::string& code,const std::string& message){return Result<std::vector<WireCommand>>::failure(error(code,message));}

}
Result<std::vector<WireCommand>> serialize(const MachineConfig& config,const MachineIntent& intent,const MachineSnapshot& snapshot,const std::optional<std::string>& reported_build){
 const auto resolved=resolve_profile(config.profile);if(!resolved.ok)return Result<std::vector<WireCommand>>::failure(resolved.error);
 auto kind=operation_kind(intent);const auto spec=std::find_if(resolved.value.operations.begin(),resolved.value.operations.end(),[&](const OperationSpec& v){return v.kind==kind;});
 if(spec==resolved.value.operations.end())return reject("unsupported_operation","No evidenced operation mapping");
 if(!capability(config.profile,spec->capability))return reject("missing_capability","Required configured capability: "+spec->capability);
 std::string text,response=kind;using K=MachineIntent::Kind;
 switch(intent.kind){
 case K::query:{const std::map<std::string,std::string> queries{{"machine_config",config.profile.firmware_generation==MachineProfile::Generation::v1?"cat /sd/config -d 0":"cat /sd/config.ini -d"},{"firmware_identity","M115"},{"installation_identity","cat /sd/www/sc-installation-id.txt 1"},{"work_systems","$#"},{"modal_state","$G"},{"status","get status"},{"position","M114"},{"temperature","M105"},{"endstops","M119"},{"homing","G28.6"},{"job_progress","M27"},{"job_time","progress"}};auto it=queries.find(intent.query_kind);if(it==queries.end())return reject("unsupported_operation","Unknown typed query");text=it->second;break;}
 case K::home:{
  if(snapshot.machine_state!="Idle"||(snapshot.job.state=="running"||snapshot.job.state=="starting"||snapshot.job.state=="pause_requested"||snapshot.job.state=="resume_requested"||snapshot.job.state=="cancelling"||snapshot.job.state=="suspended"||snapshot.job.state=="paused"))return reject("busy","Home requires current Idle state without active file");
  if(intent.axes.empty()||intent.axes.size()>6)return reject("invalid_axis","Home requires explicit unique axes");
  std::set<std::string> unique;
  std::string letters;
  for(const auto& axis:intent.axes){auto it=config.profile.axis_map.find(axis);if(it==config.profile.axis_map.end()||!unique.insert(axis).second)return reject("invalid_axis","Unknown or duplicate home axis");letters+=" "+it->second+"0";}
  auto grbl=config.profile.capabilities.find("protocol.grbl_mode");if(grbl==config.profile.capabilities.end())return reject("invalid_profile","Homing requires explicit protocol.grbl_mode");text=(grbl->second?"G28.2":"G28")+letters;break;
 }
 case K::jog:{
  if(intent.axis=="E"&&capability(config.profile,"jog.extruder")){
   if(!filament_hotend(config.profile))return reject("unsupported_operation","Filament requires a single mapped V2 hotend");
   if(!reported_build||reported_build!=config.profile.firmware_version)return reject("firmware_identity_mismatch","Verify the configured firmware before feeding filament");
   if(!filament_ready(config.profile,snapshot))return reject("busy","Check hotend readings, tool and idle state before feeding filament");
   if((std::abs(intent.delta)!=1&&std::abs(intent.delta)!=5)||intent.feed_rate!=60)
    return reject("out_of_range","Filament moves require 1 or 5 mm at 60 mm/min");
   text="$J -r E"+std::to_string(int(intent.delta))+" F60";
   break;
  }
  auto axis=config.profile.axis_map.find(intent.axis);
  if(axis==config.profile.axis_map.end())return reject("invalid_axis","Unknown jog axis");
  const bool rotary_letter=axis->second=="A"||axis->second=="B"||axis->second=="C";
  auto unit=config.profile.units.find(intent.axis);
  const bool rotary=rotary_letter&&unit!=config.profile.units.end()&&unit->second=="degree";
  if(unit==config.profile.units.end()||(unit->second!="mm"&&!rotary))return reject("invalid_unit","Jog requires millimetres or a rotary A/B/C axis in degrees");
  auto support=config.profile.capabilities.find("jog.rotary");
  if(rotary&&(support==config.profile.capabilities.end()||!support->second))return reject("unsupported_operation","Rotary jogging requires explicit profile support");
  if(rotary&&(!reported_build||reported_build->empty()||reported_build!=config.profile.firmware_version))
   return reject("firmware_identity_mismatch","Rotary jogging requires the configured build on the live transport");
  if((snapshot.machine_state!="Idle"&&snapshot.machine_state!="Jog")||(snapshot.job.state=="running"||snapshot.job.state=="starting"||snapshot.job.state=="pause_requested"||snapshot.job.state=="resume_requested"||snapshot.job.state=="cancelling"||snapshot.job.state=="suspended"||snapshot.job.state=="paused")||snapshot.timestamp==0)return reject("busy","Jog requires a current observed Idle or Jog state");
  if(!std::isfinite(intent.delta)||intent.delta==0||!std::isfinite(intent.feed_rate)||intent.feed_rate<=0)return reject("out_of_range","Jog requires finite nonzero delta and positive feed per minute");
  const bool physical=capability(config.profile,"jog.machine_limits");
  if(physical&&!complete_travel(config.profile,intent.axis))return reject("invalid_profile","Machine travel requires position and feed bounds");
  if(physical&&!referenced(snapshot,intent.axis))return reject("busy","Machine travel requires a referenced axis");
  auto range=config.profile.axis_limits.find(intent.axis);
  if(snapshot.machine_state=="Jog"&&range!=config.profile.axis_limits.end()&&(range->second.min||range->second.max))return reject("busy","A bounded axis accepts the next jog only after the previous motion ended");
  if(rotary&&(range==config.profile.axis_limits.end()||!range->second.min||!range->second.max||!range->second.max_feed_rate))
   return reject("invalid_profile","Rotary jogging requires position and feed bounds");
  auto delta=format_decimal(intent.delta),feed=format_decimal(intent.feed_rate);
  if(!delta.ok)return Result<std::vector<WireCommand>>::failure(delta.error);
  if(!feed.ok)return Result<std::vector<WireCommand>>::failure(feed.error);
  if(delta.value=="0"||feed.value=="0")return reject("out_of_range","Jog below command precision");
  if(range!=config.profile.axis_limits.end()){
   const auto encoded_delta=parse_decimal(delta.value),encoded_feed=parse_decimal(feed.value);
   if(!encoded_delta.ok)return Result<std::vector<WireCommand>>::failure(encoded_delta.error);
   if(!encoded_feed.ok)return Result<std::vector<WireCommand>>::failure(encoded_feed.error);
   if(range->second.max_feed_rate&&std::max(intent.feed_rate,encoded_feed.value)>*range->second.max_feed_rate)
    return reject("out_of_range","Jog exceeds configured feed bound");
   if(range->second.min||range->second.max){
    // A machine travel envelope stays fixed when G54 or a later M114 changes the displayed work position.
    const bool machine_limits=rotary||physical;
    const auto& positions=machine_limits?snapshot.status_machine_axes:rotary_letter?snapshot.machine_axes:snapshot.axes;
    auto position=positions.find(intent.axis);
    if(position==positions.end()||position->second.validity!=Validity::known||!position->second.value||position->second.unit!=unit->second||
       !snapshot.status_observed_at||position->second.observed_at!=*snapshot.status_observed_at)return reject("busy","Bounded jog requires a fresh position in the configured units");
    if(physical&&(*position->second.value<*range->second.min||*position->second.value>*range->second.max))
     return reject("out_of_range","Jog starts outside machine travel");
    const double target=*position->second.value+intent.delta,encoded_target=*position->second.value+encoded_delta.value;
    if(!std::isfinite(target)||(range->second.min&&std::min(target,encoded_target)<*range->second.min)||
       (range->second.max&&std::max(target,encoded_target)>*range->second.max))
     return reject("out_of_range","Jog exceeds configured axis range");
   }
  }
  text="$J -r "+axis->second+delta.value+" F"+feed.value;
  break;
 }
 case K::probe_search:{
  const auto& p=config.profile;
  const auto& profile=snapshot.interface_profile;
  if(!reported_build || reported_build->empty() || reported_build!=p.firmware_version)
   return reject("firmware_identity_mismatch","Probe search needs a verified build");
  if(profile.status!="ready" || !profile.probe || snapshot.probe!="open" ||
     !idle_without_file(snapshot) || !snapshot.alarms.empty() || snapshot.door=="open" ||
     snapshot.connection_state!=MachineSnapshot::ConnectionState::connected)
   return reject("busy","Probe search requires an idle machine and an open probe");
  const auto off=[](const std::optional<Measurement>& m){
   return m && m->validity==Validity::known && m->value==0;
  };
  if((profile.spindle && (!snapshot.spindle || !off(snapshot.spindle->speed))) ||
     (profile.laser && (!snapshot.laser || !off(snapshot.laser->power))))
   return reject("busy","Confirm spindle and laser are off");
  const auto axis=p.axis_map.find(intent.axis);
  const auto limits=p.axis_limits.find(intent.axis);
  const auto position=snapshot.status_machine_axes.find(intent.axis);
  const auto homed=snapshot.homed.find(intent.axis);
  if(axis==p.axis_map.end() || axis->second.size()!=1 || std::string("XYZ").find(axis->second)==std::string::npos ||
     !capability(p,"probe_search."+axis->second) || limits==p.axis_limits.end() ||
     !limits->second.min || !limits->second.max || !limits->second.max_feed_rate)
   return reject("invalid_axis","Probe axis needs explicit support and travel limits");
  if(homed==snapshot.homed.end() || homed->second!="known_homed" || position==snapshot.status_machine_axes.end() ||
     position->second.validity!=Validity::known || position->second.unit!="mm" || !position->second.value ||
     !snapshot.status_observed_at || position->second.observed_at!=*snapshot.status_observed_at)
   return reject("busy","Probe axis needs a fresh referenced machine position");
  auto delta=format_decimal(intent.delta),feed=format_decimal(intent.feed_rate);
  const double start=*position->second.value;
  if(!delta.ok || !feed.ok || std::abs(intent.delta)<0.001 || intent.feed_rate<0.001 ||
     (axis->second=="Z" && intent.delta>0) || intent.feed_rate>*limits->second.max_feed_rate ||
     parse_decimal(feed.value).value>*limits->second.max_feed_rate ||
     !std::isfinite(start) || std::min({start,start+intent.delta,start+parse_decimal(delta.value).value})<*limits->second.min ||
     std::max({start,start+intent.delta,start+parse_decimal(delta.value).value})>*limits->second.max)
   return reject("out_of_range","Search exceeds travel or feed limits");
  if(intent.probe_sample){
   if(axis->second!="Z" || !capability(p,"probe_sample.Z"))
    return reject("missing_capability","Only qualified downward samples may miss");
   response="probe_sample";
  }
  text=std::string(intent.probe_sample?"G38.3 ":"G38.2 ")+axis->second+delta.value+" F"+feed.value;
  break;
 }
 case K::move_absolute_xy:{
  const auto& target=intent.absolute_target;
  if(!target)return reject("malformed_request","Absolute move target is missing");
  if(!reported_build||reported_build->empty()||reported_build!=config.profile.firmware_version)
   return reject("firmware_identity_mismatch","Coordinated movement requires the configured build on the live transport");
  if(snapshot.connection_state!=MachineSnapshot::ConnectionState::connected||!idle_without_file(snapshot)||
     target->session_id!=snapshot.session_id||!snapshot.work_offset||
     snapshot.work_offset->validity!=Measurement::Validity::known||snapshot.work_offset->value!=double(target->work_offset))
   return reject("busy","Absolute move requires an idle controller in the selected session and work frame");
  const auto current_mm=[&](const auto& axes,const std::string& id)->std::optional<double>{
   auto field=axes.find(id);
   if(field==axes.end()||field->second.validity!=Measurement::Validity::known||field->second.unit!="mm"||
      !snapshot.status_observed_at||field->second.observed_at!=*snapshot.status_observed_at)return std::nullopt;
   return field->second.value;
  };
  const auto feed=format_decimal(intent.feed_rate);
  if(!feed.ok)return Result<std::vector<WireCommand>>::failure(feed.error);
  const auto encoded_feed=parse_decimal(feed.value);
  if(!encoded_feed.ok)return Result<std::vector<WireCommand>>::failure(encoded_feed.error);
  std::string words;
  for(const char axis:std::string("XY")){
   const auto mapped=std::find_if(config.profile.axis_map.begin(),config.profile.axis_map.end(),
      [&](const auto& entry){return entry.second.size()==1&&entry.second.front()==axis;});
   if(mapped==config.profile.axis_map.end())return reject("invalid_axis","Absolute move requires mapped millimetre XY axes");
   const auto& id=mapped->first;const auto unit=config.profile.units.find(id);
   if(unit==config.profile.units.end()||unit->second!="mm")return reject("invalid_axis","Absolute move requires mapped millimetre XY axes");
   const auto work=current_mm(snapshot.status_work_axes,id),machine=current_mm(snapshot.status_machine_axes,id);
   const double value=axis=='X'?target->x:target->y,origin=axis=='X'?target->origin_x:target->origin_y;
   if(!work||!machine||std::abs(*machine-*work-origin)>0.01)
    return reject("busy","Absolute move requires a current paired XY position in the selected origin");
   const bool physical=capability(config.profile,"jog.machine_limits");
   if(physical&&!complete_travel(config.profile,id))return reject("invalid_profile","Machine travel requires position and feed bounds");
   if(physical&&!referenced(snapshot,id))return reject("busy","Machine travel requires a referenced axis");
   const auto limits=config.profile.axis_limits.find(id);
   if(limits==config.profile.axis_limits.end()||!limits->second.min||!limits->second.max)
    return reject("out_of_range","Absolute move requires configured travel bounds");
   const auto& range=limits->second;
   // $J is relative. Check both the reviewed origin and the actual paired
   // position because the allowed origin tolerance can straddle a limit.
   const double start=physical?*machine:*work;
   const auto outside=[&](double point){
    return !std::isfinite(point)||point<*range.min||point>*range.max;
   };
   if(outside(start)||outside(physical?value+origin:value)||(physical&&outside(start+(value-*work)))||
      (range.max_feed_rate&&std::max(intent.feed_rate,encoded_feed.value)>*range.max_feed_rate))
    return reject("out_of_range","Absolute move is outside configured travel or feed bounds");
   const auto delta=format_decimal(value-*work);
   if(!delta.ok)return Result<std::vector<WireCommand>>::failure(delta.error);
   const auto encoded=parse_decimal(delta.value);
   if(!encoded.ok||outside(start+encoded.value))
    return reject("out_of_range","Encoded absolute move exceeds configured travel bounds");
   if(delta.value!="0")words+=" "+mapped->second+delta.value;
  }
  if(words.empty()||intent.feed_rate<=0||feed.value=="0")return reject("out_of_range","Absolute move is below command precision");
  text="$J -r"+words+" F"+feed.value;
  break;
 }
 case K::set_output:{
  auto mapping=std::find_if(config.profile.output_map.begin(),config.profile.output_map.end(),[&](const OutputMapping& output){return output.id==intent.output_id;});
  if(mapping==config.profile.output_map.end())return reject("unsupported_operation","No host output mapping for identity");
  auto dialect=output_dialect(config.profile,*mapping);
  if(!dialect)return reject("unsupported_operation","Output encoding not evidenced for generation/module");
  if(intent.unit!=mapping->unit)return reject("invalid_unit","Output unit differs from host mapping");
  if(mapping->kind==OutputMapping::Kind::heater&&mapping->tool&&!(snapshot.tool&&snapshot.tool->validity==Measurement::Validity::known&&snapshot.tool->value==double(*mapping->tool)))
   return reject("busy","This hotend can be set only while its tool is selected");
  if(mapping->kind==OutputMapping::Kind::switch_){
   if(intent.value!=0&&intent.value!=1)return reject("out_of_range","A switch takes 0 or 1");
   text=intent.value!=0?mapping->write.on_code:*mapping->write.off_code;break;
  }
  if(!std::isfinite(intent.value)||intent.value<mapping->min||intent.value>mapping->max)return reject("out_of_range","Output outside configured range");
  auto number=format_decimal(intent.value*dialect->scale);if(!number.ok)return Result<std::vector<WireCommand>>::failure(number.error);text=intent.value==0&&mapping->write.off_code?*mapping->write.off_code:mapping->write.on_code+" S"+number.value;break;
 }
 case K::job_list:{
  if(intent.prefix.size()>120)return reject("malformed_request","Invalid filename prefix");
  for(unsigned char c:intent.prefix)if(c<32||c==127||c=='/'||c=='\\')return reject("malformed_request","Invalid filename prefix");
  auto mode=config.profile.capabilities.find("protocol.grbl_mode");if(config.profile.firmware_generation==MachineProfile::Generation::v2&&(mode==config.profile.capabilities.end()||mode->second))return reject("unsupported_operation","M20 requires explicitly non-GRBL profile");text="M20";
  if(!intent.path.empty()&&config.profile.firmware_generation==MachineProfile::Generation::v2){
   auto directory=intent.path;
   if(directory.back()=='/')directory.pop_back();
   if(directory!="/sd"){
    auto checked=board_path(directory,120,config.profile.firmware_generation);
    if(!checked.ok||checked.value.absolute!=directory)return reject("unrepresentable_path","Expected an absolute SD directory");
   }
   text="ls "+directory;
  }
  break;}
 case K::job_move:
 case K::job_delete:{
  const auto& profile=config.profile;
  const auto grbl=profile.capabilities.find("protocol.grbl_mode");
  if(profile.firmware_generation!=MachineProfile::Generation::v2||grbl==profile.capabilities.end()||grbl->second||!capability(profile,"job.list"))
   return reject("unsupported_operation","File changes require non-GRBL V2 directory listings");
  if(!snapshot.timestamp||snapshot.machine_state!="Idle"||!(snapshot.job.state=="complete"||(snapshot.job.state=="unknown"&&!snapshot.job.path)))
   return reject("busy","Finish the current job before editing files");
  auto valid=[&](const std::string& value){
   auto path=board_path(value,120,profile.firmware_generation);
   static const std::regex program(R"(^/sd/([a-zA-Z0-9_-]([a-zA-Z0-9_. -]*[a-zA-Z0-9_-])?/)*[a-zA-Z0-9_-][a-zA-Z0-9_. -]*\.(gcode|gco|nc|ngc|tap|g)$)",std::regex::icase);
   return path.ok&&path.value.absolute==value&&std::regex_match(value,program);
  };
  if(!valid(intent.path)||!snapshot.job_listing)return reject("unrepresentable_path","Expected a listed SD program");
  const auto& entries=snapshot.job_listing->entries;
  if(std::count_if(entries.begin(),entries.end(),[&](const auto& entry){return entry.path==intent.path&&entry.selectable&&entry.kind!="directory";})!=1)
   return reject("selection_changed","Refresh the folder and review the file again");
  if(intent.kind==K::job_move){
   auto fold=[](std::string value){for(auto& c:value)c=char(std::tolower(static_cast<unsigned char>(c)));return value;};
   if(!valid(intent.target)||std::any_of(entries.begin(),entries.end(),[&](const auto& entry){return fold(entry.path)==fold(intent.target);}))
    return reject("unrepresentable_path","Choose a new absolute SD program path");
   text="mv \""+intent.path+"\" \""+intent.target+"\"";
  }else text="rm \""+intent.path+"\"";
  break;}
 case K::job_select:{auto path=board_path(intent.path,120,config.profile.firmware_generation);if(!path.ok)return Result<std::vector<WireCommand>>::failure(path.error);if(snapshot.job.state=="running"||snapshot.job.state=="starting"||snapshot.job.state=="pause_requested"||snapshot.job.state=="resume_requested"||snapshot.job.state=="cancelling"||snapshot.job.state=="suspended"||snapshot.job.state=="paused")return reject("busy","A job is already active. You can browse files now and select one after the job ends.");text="M23 "+path.value.relative;break;}
 case K::job_start:if(snapshot.job.state!="selected"||!snapshot.job.path)return reject("busy","Start requires acknowledged selection");if(!intent.path.empty()&&intent.path!=*snapshot.job.path)return reject("selection_changed","Reviewed program no longer matches controller selection");text="M24";break;
 case K::job_pause:if(snapshot.job.state!="running")return reject("busy","Pause requires observed running file");text="M25";break;
 case K::job_resume:if(snapshot.job.state!="paused"||!snapshot.job.path)return reject("busy","Resume requires observed M25 pause of selected file");text="M24";break;
 case K::job_cancel:
  if(!snapshot.job.path||snapshot.job.path->empty()||(!intent.path.empty()&&intent.path!=*snapshot.job.path))return reject("selection_changed","Reviewed job no longer matches controller playback");
  if(snapshot.job.state!="running"&&snapshot.job.state!="paused"&&snapshot.job.state!="suspended"&&snapshot.job.state!="pause_requested"&&snapshot.job.state!="resume_requested")return reject("busy","Reviewed job is no longer active");
  text="abort";response="abort";break;
 case K::stop:if(config.profile.firmware_generation==MachineProfile::Generation::v2)return Result<std::vector<WireCommand>>::success({WireCommand{std::string(1,char(24)),"halt_v2",spec->meaning,true}});text="M112";break;
 case K::set_override:{
  if(intent.target!="feed"&&intent.target!="speed"&&intent.target!="flow")return reject("malformed_request","Override target must be feed, speed or flow");
  if(!capability(config.profile,"override."+intent.target))return reject("missing_capability","Required configured capability: override."+intent.target);
  if(intent.target!="feed"&&capability(config.profile,intent.target=="flow"?"override.speed":"override.flow"))return reject("invalid_profile","M221 cannot serve both flow and speed overrides");
  double minimum=10,maximum=200;auto bounds=config.profile.override_limits.find(intent.target);if(bounds!=config.profile.override_limits.end()){minimum=bounds->second.min.value_or(10);maximum=bounds->second.max.value_or(200);}
  if(!std::isfinite(intent.percent)||intent.percent<minimum||intent.percent>maximum)return reject("out_of_range","Override outside configured percent range");
  text=(intent.target=="feed"?"M220 S":"M221 S")+std::to_string(static_cast<int>(std::floor(intent.percent+0.5)));break;
 }
 case K::set_babystep:{
  auto axis=config.profile.axis_map.find(intent.axis);if(axis==config.profile.axis_map.end()||axis->second.size()!=1||std::string("XYZ").find(axis->second)==std::string::npos)return reject("invalid_axis","Babystep requires configured X, Y or Z axis");
  auto unit=config.profile.units.find(intent.axis);if(unit==config.profile.units.end()||unit->second!="mm")return reject("invalid_unit","Babystep requires millimetre axes");
  // Remembered file state cannot authorize motion after controller status expires.
  static const std::regex active_status("(?:Run|Hold)(?::[0-9]+)?"),idle_status("Idle(?::[0-9]+)?");
  const bool during_job=capability(config.profile,"babystep.during_job")&&(snapshot.job.state=="running"||snapshot.job.state=="paused")&&(std::regex_match(snapshot.machine_state,active_status)||(snapshot.job.state=="paused"&&std::regex_match(snapshot.machine_state,idle_status)));
  if(!during_job&&!idle_without_file(snapshot))return reject("busy","Babystep requires observed Idle without active file");
  if(!std::isfinite(intent.delta)||intent.delta==0||std::abs(intent.delta)>1)return reject("out_of_range","Babystep requires finite nonzero delta within 1 mm");
  auto number=format_decimal(intent.delta);if(!number.ok)return Result<std::vector<WireCommand>>::failure(number.error);if(number.value=="0"||number.value=="-0")return reject("out_of_range","Babystep below command precision");text="G43.2 "+axis->second+number.value;break;
 }
 case K::set_z_offset:{
  bool has_z=false;for(const auto& axis:config.profile.axis_map)has_z=has_z||axis.second=="Z";if(!has_z)return reject("invalid_axis","Z offset requires configured Z axis");
  if(!idle_without_file(snapshot))return reject("busy","Z offset requires observed Idle without active file");
  if(!std::isfinite(intent.value)||std::abs(intent.value)>50)return reject("out_of_range","Z offset must be finite within 50 mm");
  auto number=format_decimal(intent.value);if(!number.ok)return Result<std::vector<WireCommand>>::failure(number.error);text="M206 Z"+number.value;break;
 }
 case K::set_tool:{
  if(!std::isfinite(intent.tool)||std::floor(intent.tool)!=intent.tool||intent.tool<0||intent.tool>255)return reject("out_of_range","Tool must be integer 0..255");
  if(!idle_without_file(snapshot))return reject("busy","Tool select requires observed Idle without active file");
  text="T"+std::to_string(static_cast<int>(intent.tool));break;
 }
 case K::set_work_offset:{
  if(!std::isfinite(intent.index)||std::floor(intent.index)!=intent.index||intent.index<1||intent.index>9)return reject("out_of_range","Work offset must be integer 1..9");
  if(!idle_without_file(snapshot))return reject("busy","Work offset requires observed Idle without active file");
  if(!intent.zero_axes_present&&intent.zero_axes.empty()){const int system=static_cast<int>(intent.index);text=system<=6?"G"+std::to_string(53+system):"G59."+std::to_string(system-6);break;}
  if(intent.zero_axes.empty()||intent.zero_axes.size()>3)return reject("invalid_axis","Zeroing requires one to three unique axes");
  std::set<std::string> unique;std::string letters;for(const auto& id:intent.zero_axes){auto axis=config.profile.axis_map.find(id);if(axis==config.profile.axis_map.end()||axis->second.size()!=1||std::string("XYZ").find(axis->second)==std::string::npos||!unique.insert(id).second)return reject("invalid_axis","Zeroing requires unique configured X, Y or Z axes");letters+=" "+axis->second+"0";}
  text="G10 L20 P"+std::to_string(static_cast<int>(intent.index))+letters;break;
 }
 case K::unlock:if(snapshot.machine_state!="Alarm"&&snapshot.machine_state.rfind("Alarm:",0)!=0)return reject("invalid_state","Unlock requires an observed alarm");text="M999";break;
 case K::console_command:{
  if(intent.text.empty()||intent.text.size()>127)return reject("malformed_request","Console command length invalid");
  for(unsigned char c:intent.text)if(c<32||c>126||c==';'||c=='*'||c=='('||c==')')return reject("malformed_request","Console command contains forbidden delimiter");
  if((intent.text[0]=='G'||intent.text[0]=='M')&&intent.text.find_first_of("GM",2)!=std::string::npos)return reject("malformed_request","Console contains multiple G-code commands");
  if(intent.text.size()>1&&intent.text[0]=='N'&&intent.text[1]>='0'&&intent.text[1]<='9')return reject("malformed_request","Numbered console sequence unsupported");
  auto token=intent.text.substr(0,intent.text.find_first_of(" \t"));
  for(auto& c:token)if(c>='A'&&c<='Z')c+=32;
  if(token=="m28"||token=="m29"||token=="ed"||token=="load"||token=="reset"||token=="dfu"||token=="flash")return reject("malformed_request","Console input-capture or restart command unsupported");
  text=intent.text;
  break;
 }
 default:return reject("unsupported_operation","Operation has no wire command");
 }
 if(text.size()+1>std::min(config.limits.max_write_bytes,resolved.value.command_bytes))return reject("out_of_range","Command including LF exceeds selected dialect limit");
 std::vector<WireCommand> commands;if(intent.kind==K::query&&(intent.query_kind=="status"||intent.query_kind=="position")){if(config.limits.max_write_bytes<3)return reject("out_of_range","Modal observation needs three command bytes");commands.push_back({"$G\n","modal_state","Observed length mode before coordinate sample",false});}commands.push_back({text+"\n",response,spec->meaning,spec->mutating});if(commands.size()>config.limits.max_commands_per_request.value_or(8))return reject("out_of_range","Query dependencies exceed command budget");return Result<std::vector<WireCommand>>::success(std::move(commands));
}
}
