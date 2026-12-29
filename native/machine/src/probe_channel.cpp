#include "internal/service.hpp"
#include <cmath>

namespace smoothie_control::machine_detail {
namespace {
using Stage=probe::Stage;
using Point=probe::Point;
using State=probe::WriteState;
bool current_feedback(const probe::Context& context,const MachineSnapshot& snapshot,std::uint64_t now){
 const auto& id=context.observed.work.owner;
 return context.feedback_at&&*context.feedback_at<=now&&now-*context.feedback_at<=1000&&
        context.deadline>now&&context.deadline-now<=3600000&&
        id.session==snapshot.session_id&&id.epoch&&id.configuration&&id.calibration&&id.tool;
}
bool checkpoint(Stage stage){
 return stage==Stage::exchange||stage==Stage::index;
}
bool transport_supports(probe::Routine routine,const MachineProfile& profile){
 if(routine==probe::Routine::eccentricity)return capability(profile,"probe_index_feedback");
 if(routine==probe::Routine::measure_tool_rack)return capability(profile,"probe_exchange_feedback");
 return true;
}
std::vector<WireCommand> queries(){
 return {{"$G\n","modal_state","Check units and work system"},
         {"$# V\n","work_systems","Check all work and tool offsets"},
         {"G28.6\n","homing","Check referenced axes"},
         {"M27\n","job_progress","Check that file playback is idle"},
         {"M119\n","endstops","Check probe release"},
         {"get status\n","status","Check actual position"}};
}
std::optional<Point> position(const MachineSnapshot& snapshot){
 Point p{};
 if(!snapshot.configured_axes)return {};
 for(unsigned j=0;j<3;j++){
  const auto id=snapshot.configured_axes->find(std::string(1,"XYZ"[j]));
  if(id==snapshot.configured_axes->end())return {};
  const auto axis=snapshot.status_machine_axes.find(id->second);
  if(axis==snapshot.status_machine_axes.end())return {};
  const auto& v=axis->second;
  if(v.validity!=Validity::known||!v.value||!std::isfinite(*v.value)||v.unit!="mm"||
     !snapshot.status_observed_at||v.observed_at!=*snapshot.status_observed_at)return {};
  p[j]=*v.value;
 }
 return p;
}
}
bool probe_motion_ready(const MachineSnapshot& snap){
 if(!snap.alarms.empty()||snap.door=="open"||
    snap.machine_state!="Idle"||(snap.job.state!="idle"&&snap.job.state!="unknown")||snap.job.path||snap.job.reported_name||
    !snap.configured_axes)return false;
 for(char axis:std::string("XYZ")){
  const auto id=snap.configured_axes->find(std::string(1,axis));
  if(id==snap.configured_axes->end())return false;
  auto home=snap.homed.find(id->second);
  if(home==snap.homed.end()||home->second!="known_homed")return false;
 }
 return true;
}
namespace {
bool ready(const MachineSnapshot& snap,const probe::Observation& observation){
 return observation.interlocked&&observation.spindle_off&&observation.laser_off&&observation.tool_seated&&
        observation.selected_input&&observation.homed&&probe_motion_ready(snap)&&position(snap);
}
bool qualified_searches(const probe::Review& review,const MachineProfile& profile){
 const auto supports=[&](unsigned axis,bool optional){
  const std::string name(1,"XYZ"[axis]);
  return capability(profile,"probe_search."+name)&&
         (!(optional||review.contact.techniques.progressive)||capability(profile,"probe_sample."+name));
 };
 const bool guarded=review.contact.techniques.protected_positioning;
 if(guarded&&(!review.contact.qualified_clear||!supports(2,true)))return false;
 if(review.scan){
  if(!supports(2,true))return false;
  if(review.routine==probe::Routine::outside_width)return supports(review.dimensions.across,guarded);
 }
 if(review.scan||review.bore)return supports(0,guarded)&&supports(1,guarded);
 if(!transport_supports(review.routine,profile))return false;
 const auto path=probe::targets(review.routine,review.dimensions,review.layout);
 if(!path.ok)return false;
 for(const auto& item:path.value)for(unsigned i=0;i<3;i++)
  if(std::abs(item.direction[i])>1e-8&&!supports(i,review.routine==probe::Routine::part_presence))return false;
 return true;
}
std::optional<WireCommand> motion(const probe::Command& leg,Point from,const MachineProfile& profile,
                                  const probe::Review& review,probe::Command* encoded=nullptr){
 const bool searching=leg.stage==Stage::search;
 if(leg.stage<Stage::transfer||leg.stage>Stage::lift)return {};
 // Clear travel towards the part must end in a correlated no-hit.
 // Withdrawal starts on the switch, so it cannot use a probe command.
 const bool guarded=review.contact.techniques.protected_positioning&&
                    (leg.stage==Stage::transfer||leg.stage==Stage::descend);
 if(guarded&&!review.contact.qualified_clear)return {};
 const bool relative=searching||guarded;
 auto actual=leg;
 actual.target=from;
 std::string text=guarded?"G38.3":searching?(leg.sample?"G38.3":"G38.2"):"G53 G1";
 unsigned mask=0;
 // A reported XY position may differ from the requested transfer point
 // by one reporting unit. Do not turn that residual into a diagonal
 // descent. Larger differences still fail the single-plane guard below.
 const bool vertical=std::abs(leg.target[2]-from[2])>.001;
 for(unsigned i=0;i<3;i++){
  const auto delta=leg.target[i]-from[i];
  if(!searching&&((i==2)!=vertical)&&std::abs(delta)<=.001)continue;
  if(std::abs(delta)<.000001)continue;
  const std::string letter(1,"XYZ"[i]);
  if(relative&&!capability(profile,"probe_search."+letter))return {};
  if((guarded||leg.sample)&&!capability(profile,"probe_sample."+letter))return {};
  if(relative&&i==2&&delta>0)return {};
  const auto number=format_decimal(relative?delta:leg.target[i]);
  if(!number.ok||(relative&&number.value=="0"))return {};
  const auto rounded=parse_decimal(number.value);
  if(!rounded.ok)return {};
  actual.target[i]=relative?from[i]+rounded.value:rounded.value;
  text+=" "+letter+number.value;
  mask|=1u<<i;
 }
 const auto feed=format_decimal(leg.feed);
 if(!mask||mask>4||!feed.ok||leg.feed<=0||(leg.sample&&!searching))return {};
 const auto rounded_feed=parse_decimal(feed.value);
 if(!rounded_feed.ok||!(rounded_feed.value>0&&rounded_feed.value<=review.contact.feed_limit))return {};
 actual.feed=rounded_feed.value;
 for(unsigned i=0;i<3;i++)
  if(!(actual.target[i]>=review.contact.minimum[i]&&actual.target[i]<=review.contact.maximum[i]))return {};
 if(encoded)*encoded=actual;
 text+=" F"+feed.value+"\n";
 return WireCommand{text,guarded?"probe_sample":searching?(leg.sample?"probe_sample":"probe_search"):"probe_position","Probe motion",true};
}
// Exercise the real encoder for known motion bounds at Review. A Z-only
// search can still need a guarded XY transfer to a different measurement spot.
class ReviewClearance final:public probe::Clearance {
 const probe::Clearance& host_;
 const MachineProfile& profile_;
 const probe::Review& review_;
 public:
 ReviewClearance(const probe::Clearance& host,const MachineProfile& profile,const probe::Review& review)
  :host_(host),profile_(profile),review_(review){}
 bool approves(const probe::Identity& owner,Point from,const probe::Command& leg) const override{
  probe::Command encoded;
  return motion(leg,from,profile_,review_,&encoded)&&host_.approves(owner,from,encoded);
 }
};
}
probe::Session& PortableMachineService::edit_probe(){
 if(!probe_session_)probe_session_=std::make_shared<probe::Session>();
 else if(!probe_session_.unique())probe_session_=std::make_shared<probe::Session>(*probe_session_);
 return *probe_session_;
}
bool PortableMachineService::probe_enabled(const MachineSnapshot& s) const{
 const auto& profile=config_.profile;
 if(probe_route_.empty())return false;
 for(const auto& item:profile.capabilities){
  if(item.second&&item.first.compare(0,12,"probe_input.")==0&&item.first.substr(12)!=probe_route_)return false;
 }
 if(!probe_port_||s.connection_state!=Connection::connected||profile.firmware_generation!=MachineProfile::Generation::v2||
    !reported_firmware_version_||reported_firmware_version_->empty()||reported_firmware_version_!=profile.firmware_version||
    !s.interface_profile.probe||s.interface_profile.status!="ready"||service_limits(config_).max_commands<8||
    config_.limits.max_write_bytes<12)return false;
 for(const auto* flag:{"probe_cycle","probe_search","query.work_systems","query.modal_state","query.homing","query.endstops","query.job_progress","query.status","stop"})
  if(!capability(profile,flag))return false;
 return true;
}
bool PortableMachineService::probe_channel_available() const{
 // A background status read can overlap the button press. Let it finish,
 // then collect a separate complete preflight for this request. Never
 // queue behind another operator, a config change or a motion.
 const auto& active=arbiter_.active;
 const bool polling=active&&!active->parent&&!active->preempted&&!active->cancelled&&
                    !active->commands.empty()&&std::all_of(active->commands.begin(),active->commands.end(),
                     [](const WireCommand& cmd){
                      return !cmd.mutating&&cmd.response_kind!="machine_config"&&cmd.response_kind!="firmware_identity";
                     });
 return (!active||polling)&&arbiter_.queue.empty();
}
void PortableMachineService::project_probe(MachineSnapshot& snapshot) const{
 auto& caps=snapshot.capabilities;
 const bool enabled=probe_enabled(snapshot);
 caps["probe_cycle"]=enabled;
 caps["probe_tool_hold"]=tool_hold_.active();
 if(tool_hold_.active()){
  caps["job.start"]=false;caps["job.resume"]=false;caps["console"]=false;
 }
 caps["probe_qualified_only"]=true;
 for(const auto& item:probe::catalogue){
  const auto key="probe_supported."+std::string(item.key);
  caps.erase(key);
  if(tool_hold_.active()&&item.routine!=probe::Routine::breakage_check)continue;
  if(enabled&&transport_supports(item.routine,config_.profile)&&probe_port_->supports(snapshot,item.routine))
   caps[key]=true;
 }
 caps["probe_fit"]=!tool_hold_.active()&&pickup_enabled(snapshot);
 if(pickup_.occupied()){
  snapshot.probing=pickup_.progress(capability(config_.profile,"probe_fit_cutter"));
  caps["probe_stop"]=pickup_.moving();
  caps["probe_discard"]=!pickup_.moving();
  caps["probe_start"]=pickup_.reviewed()&&caps["probe_fit"]&&probe_channel_available();
  return;
 }
 if(!probe_session_)return;
 if(enabled&&!probe_session_->active()&&!probe_session_->history().records().empty())
  snapshot.probe_history=probe_session_->history().reports();
 if(!probe_session_->occupied())return;
 const auto& cycle=probe_session_->cycle();
 snapshot.probing=cycle.progress(position(snapshot));
 if(cycle.command().stage>=Stage::transfer&&cycle.command().stage<=Stage::lift)
  snapshot.probing->review+="\nProbe input "+snapshot.probe.value_or("unknown");
 if(probe_check_failure_&&cycle.command().stage==Stage::stopped&&
    cycle.proposal().state()!=State::awaiting_readback&&!cycle.proposal().readback())
  snapshot.probing->review=std::string(probe_check_failure_)+"\n"+snapshot.probing->review;
 if(tool_hold_.active()&&cycle.command().stage==Stage::result)
  snapshot.probing->review="Tool hold: recheck T"+std::to_string(cycle.reviewed().before.owner.tool)+"\n"+snapshot.probing->review;
 caps["probe_stop"]=probe_session_->active();
 caps["probe_reconcile"]=enabled&&cycle.proposal().state()==State::awaiting_readback&&probe_channel_available();
 caps["probe_discard"]=!probe_session_->active();
 caps["probe_start"]=enabled&&probe_channel_available()&&(cycle.command().stage==Stage::review||checkpoint(cycle.command().stage));
 caps["probe_apply"]=enabled&&cycle.proposal().state()==State::review&&probe_channel_available()&&capability(config_.profile,"probe_write");
}
void PortableMachineService::request_probe(const MachineRequest& request){
 const auto& intent=request.intent;
 const auto& input=*intent.selection;
 const auto snapshot=telemetry_.export_snapshot();
 const auto* spec=probe::find(input.routine);
 auto reject=[&](const char* reason){complete(request,Result<JsonValue>::failure(error("invalid_state",reason)),DeliveryState::not_sent);};
 const bool fit=input.routine=="fit_probe";
 if(tool_hold_.active()&&input.routine!="breakage_check")return reject("Recheck the broken tool first");
 if((!spec&&!fit)||input.session!=snapshot.session_id||!probe_channel_available())
  return reject("Wait for a free controller channel");
 probe_check_failure_=nullptr;
 if(fit){
  if(probe_session_&&probe_session_->occupied())return reject("Discard the previous review");
  if(intent.target=="discard"&&pickup_.matches(input)&&!pickup_.moving()){
   pickup_={};dirty_=true;complete(request,Result<JsonValue>::success(true),DeliveryState::not_sent);return;
  }
  if(!pickup_enabled(snapshot))return reject("No qualified probe rack");
  if(intent.target=="review"&&!pickup_.occupied()&&probe_number_!=UINT32_MAX)++probe_number_;
  else if(intent.target!="start"||!pickup_.reviewed()||!pickup_.matches(input))return reject("Review probe pickup first");
  probe_query_at_=now_;
  if(!arbiter_.enqueue(operation(request,queries())))return reject("Controller queue full");
  return;
 }
 if(pickup_.occupied())return reject("Finish probe pickup first");
 if(intent.target=="discard"){
  if(!probe_session_||!edit_probe().discard(input))return reject("Cannot discard an active or stale cycle");
  dirty_=true;complete(request,Result<JsonValue>::success(true),DeliveryState::not_sent);return;
 }
 if(!probe_enabled(snapshot)||!transport_supports(spec->routine,config_.profile)||!probe_port_->supports(snapshot,spec->routine))
  return reject("Unqualified controller or operation");
 if(intent.target=="review"){
  if((probe_session_&&probe_session_->occupied())||probe_number_==UINT32_MAX)return reject("Discard the previous review");
  ++probe_number_;
 }else if(intent.target=="reconcile"){
  if(!probe_session_||probe_number_!=input.run||probe_session_->cycle().reviewed().routine!=spec->routine||
     probe_session_->cycle().proposal().state()!=State::awaiting_readback)return reject("No uncertain write for this run");
 }else if(intent.target=="start"&&probe_session_&&checkpoint(probe_session_->cycle().command().stage)){
  if(!probe_session_->confirms(input))return reject("Check the current tool or index prompt");
 }else if(!probe_session_||probe_session_->active()||probe_number_!=input.run)return reject("No current review");
 if(intent.target=="apply"&&!capability(config_.profile,"probe_write"))return reject("Work write unavailable");
 probe_query_at_=now_;
 if(!arbiter_.enqueue(operation(request,queries())))return reject("Controller queue full");
}
bool PortableMachineService::controller_probe_current() const{
 // A newer host reading can replace the display label, but cannot supply
 // the value for a pin identified by this cycle's M119 report.
 const auto input=telemetry_.labels.find("probe");
 return probe_input_seen_&&!telemetry_.host_keys.count("probe")&&input!=telemetry_.labels.end()&&
        input->second.validity==Validity::known&&input->second.observed_at>=probe_query_at_;
}
bool PortableMachineService::probe_wire_valid(const WireCommand& wire) const{
 if(!controller_probe_current()||!telemetry_.playback_idle_observed_at||*telemetry_.playback_idle_observed_at<probe_query_at_)return false;
 const auto snapshot=telemetry_.export_snapshot();
 if(pickup_.occupied()){
  if(!pickup_enabled(snapshot)||!probe_motion_ready(snapshot)||!pickup_.moving()||wire.text!=pickup_.wire()||
     wire.text.size()>config_.limits.max_write_bytes||snapshot.probe!="open")return false;
  auto evidence=probe_port_->rack(snapshot,now_);
  const auto point=position(snapshot);
  return evidence&&point&&pickup_.at_step(*evidence,*point,now_);
 }
 if(!probe_session_||!probe_enabled(snapshot)||wire.text.size()>config_.limits.max_write_bytes)return false;
 const auto& run=probe_session_->cycle();
 const auto& review=run.reviewed();
 if(!probe_port_->supports(snapshot,review.routine)||now_>review.deadline)return false;
 auto current=probe_port_->observe(snapshot,review.routine,now_);
 if(!current||!current_feedback(*current,snapshot,now_)||!ready(snapshot,current->observed)||
    !probe_session_->still_qualified(*current))return false;
 auto owner=current->observed.work.owner;
 owner.run=probe_number_;owner.session=snapshot.session_id;
 auto expected=review.before.owner;
 if(review.routine==probe::Routine::measure_tool_rack)expected.tool=run.command().tool;
 if(!owner.matches(expected))return false;
 if(review.routine==probe::Routine::eccentricity&&
    (!current->indexable||current->observed.index_degrees!=run.command().index_degrees))return false;
 if(review.routine==probe::Routine::measure_tool_rack&&!current->exchange)return false;
 if(probe_readback_)return snapshot.probe=="open"&&capability(config_.profile,"probe_write")&&wire.response_kind=="probe_write";
 const auto cmd=run.command();
 if(cmd.stage!=Stage::withdraw&&snapshot.probe!="open")return false;
 const auto from=*position(snapshot);
 // Check what the controller will receive, including omitted stationary
 // axes and the rounding of relative moves at the machine limits.
 probe::Command actual;
 const auto generated=motion(cmd,from,config_.profile,review,&actual);
 if(!generated||generated->text!=wire.text||!(actual.feed<=current->feed_limit))return false;
 for(unsigned i=0;i<3;i++)
  if(!(actual.target[i]>=current->minimum[i]&&actual.target[i]<=current->maximum[i]))return false;
 return probe_port_->approves(owner,from,actual);
}
bool PortableMachineService::pickup_enabled(const MachineSnapshot& snapshot)const{
 const auto& p=config_.profile;
 return probe_enabled(snapshot)&&capability(p,"probe_fit")&&p.firmware_version=="native-experimental"&&
        p.id.compare(0,6,"bench-")==0&&p.transport.kind==TransportConfig::Kind::websocket&&
        !capability(p,"protocol.grbl_mode");
}
bool PortableMachineService::pickup_boundary(PendingOperation& op,const MachineSnapshot& snapshot){
 const auto& request=*op.parent;
 if(!pickup_enabled(snapshot)||!authorize(config_,request,now_).ok||!snapshot.status_observed_at||
    *snapshot.status_observed_at<probe_query_at_||snapshot.session_id!=request.intent.selection->session||
    !controller_probe_current()||snapshot.probe!="open"||!probe_motion_ready(snapshot))return false;
 const auto point=position(snapshot);
 if(!point)return false;
 const auto& profile=config_.profile;
 for(const auto& axis:std::array<std::pair<char,double>,3>{{{'X',40},{'Y',285},{'Z',-52}}}){
  const auto& id=snapshot.configured_axes->at(std::string(1,axis.first));
  auto l=profile.axis_limits.find(id);
  if(!telemetry_.homed.count(id)||telemetry_.homed.at(id).observed_at<probe_query_at_||
     !profile.units.count(id)||profile.units.at(id)!="mm"||l==profile.axis_limits.end()||
     !l->second.min||!l->second.max||*l->second.min>std::min(0.,axis.second)||*l->second.max<std::max(0.,axis.second))return false;
 }
 probe::WorkObservation frame;
 frame.owner.session=snapshot.session_id;frame.owner.run=probe_number_;frame.observed_at=now_;
 const auto evidence=probe_port_->rack(snapshot,now_);
 if(!evidence||!probe::read_work_frame(frame,modal_,work_dump_)||!pickup_.accept(*evidence,*point,frame))return false;
 modal_.clear();work_dump_.clear();dirty_=true;
 if(!pickup_.moving()){
  finish_operation(Result<JsonValue>::success(JsonValue::Object{{"run",double(probe_number_)}}),op.delivery);
  return true;
 }
 op.commands=queries();
 // In V2 Robot::handle_dwell drains the planner before sleeping. Only
 // the non-GRBL Bench profile uses P in milliseconds.
 if(pickup_.dwell())op.commands.insert(op.commands.begin(),{"G4 P100\n","probe_idle","Wait for drawbar"});
 else op.commands.insert(op.commands.begin(),{"M400\n","probe_idle","Check planner"});
 op.commands.insert(op.commands.begin(),{pickup_.wire(),"probe_pickup","Load simulated T1",true});
 op.index=0;op.wire_key.reset();op.delivery=DeliveryState::not_sent;
 return true;
}
bool PortableMachineService::probe_boundary(PendingOperation& op){
 const auto& request=*op.parent;
 const auto& intent=request.intent;
 const auto& input=*intent.selection;
 const auto* spec=probe::find(input.routine);
 const auto snapshot=telemetry_.export_snapshot();
 probe_check_failure_=nullptr;
 auto reject=[&](const char* reason){probe_check_failure_=reason;return false;};
 if(!telemetry_.playback_idle_observed_at||*telemetry_.playback_idle_observed_at<probe_query_at_)
  return reject("File playback not confirmed idle. Check paused and suspended jobs.");
 if(input.routine=="fit_probe")return pickup_boundary(op,snapshot);
 if(!spec||!probe_enabled(snapshot)||!probe_port_->supports(snapshot,spec->routine)||
    !authorize(config_,request,now_).ok||!snapshot.status_observed_at||*snapshot.status_observed_at<probe_query_at_||
    snapshot.session_id!=input.session)return false;
 auto context=probe_port_->observe(snapshot,spec->routine,now_);
 if(!context||!current_feedback(*context,snapshot,now_))
  return reject("No matching machine feedback. Check tool and position.");
 if(!ready(snapshot,context->observed))return reject("Machine not ready. Check idle state and interlocks.");
 auto& o=context->observed;
 if((spec->routine==probe::Routine::eccentricity&&!context->indexable)||
    (spec->routine==probe::Routine::measure_tool_rack&&!context->exchange))return false;
 o.position=*position(snapshot);
 if(!controller_probe_current()||
    (snapshot.probe!="open"&&snapshot.probe!="triggered"))return reject("Probe input unknown. Check the probe connection.");
 o.input_open=snapshot.probe=="open";
 o.work.owner.run=probe_number_;o.work.owner.session=snapshot.session_id;
 o.work.observed_at=now_;o.work.idle=true;o.work.authorized=true;
 if(o.work.owner.machine!=config_.profile.id||!probe::read_work_frame(o.work,modal_,work_dump_))
  return reject("Cannot verify work offsets. Check the controller registers.");
 for(unsigned j=0;j<3;j++){
  const auto& id=snapshot.configured_axes->at(std::string(1,"XYZ"[j]));
  const auto limits=config_.profile.axis_limits.find(id);
  auto unit=config_.profile.units.find(id);
  if(!telemetry_.homed.count(id)||telemetry_.homed.at(id).observed_at<probe_query_at_||
     unit==config_.profile.units.end()||unit->second!="mm"||limits==config_.profile.axis_limits.end())return false;
  const auto& l=limits->second;
  if(!l.min||!l.max||!l.max_feed_rate||!(context->minimum[j]>=*l.min&&context->maximum[j]<=*l.max&&
     context->feed_limit<=*l.max_feed_rate))return false;
 }
 auto& session=edit_probe();
 const auto& cycle=session.cycle();
 o.sequence=cycle.command().sequence;
 o.response=hit_?(clear_sample_?probe::Response::clear:probe::Response::hit):probe::Response::arrived;
 o.contact=clear_sample_?std::nullopt:hit_;
 if(clear_sample_&&hit_)for(unsigned i=0;i<3;i++)if(std::abs((*hit_)[i]-o.position[i])>.001)return false;
 if(intent.target=="start"&&cycle.reviewed().contact.techniques.protected_positioning&&
    (cycle.command().stage==Stage::transfer||cycle.command().stage==Stage::descend)){
  if(!clear_sample_||!hit_||!o.input_open)return false;
  o.response=probe::Response::arrived;
 }
 hit_.reset();clear_sample_=false;modal_.clear();work_dump_.clear();dirty_=true;
 std::optional<WireCommand> next;
 if((intent.target=="start"||(intent.target=="apply"&&!probe_readback_))&&!session.still_qualified(*context))
  return reject("Probe setup changed. Review again.");
 if(intent.target=="review"){
  const auto setup=probe::recipe(input,*context);
  if(setup.ok&&!tool_hold_.accepts(setup.value))
   return reject("Recheck the same tool slot and reference without raising the loss limit.");
  if(!setup.ok||!qualified_searches(setup.value,config_.profile))return false;
  const ReviewClearance clearance(*probe_port_,config_.profile,setup.value);
  if(!session.review(input,*context,clearance))return false;
 }else if(intent.target=="start"){
  if(cycle.command().stage==Stage::review){
   if(!session.start(input,o,*probe_port_))return false;
  }else if(!session.advance(*context,*probe_port_))return false;
  if(cycle.result())tool_hold_.completed(cycle.reviewed(),*cycle.result());
  // Finish this activation at clearance. No exchange/index command is
  // synthesized. A new activation must read back the requested change.
  if(session.active()&&!checkpoint(cycle.command().stage)){
   next=motion(cycle.command(),o.position,config_.profile,cycle.reviewed());
   if(!next)return false;
  }
 }else if(intent.target=="reconcile"&&o.input_open){
  // Read only. No path from this action can issue or retry a G10.
  const auto outcome=session.verify(o.work);
  if(outcome!=State::verified&&outcome!=State::unchanged)return false;
 }else if(intent.target=="apply"&&o.input_open){
  if(probe_readback_){
   if(session.verify(o.work)!=State::verified)return false;
  }else{
   const auto line=session.apply(input,o.work);
   if(!line.ok)return false;
   next=WireCommand{line.value,"probe_write","Apply reviewed work coordinates",true};
   probe_readback_=true;
  }
 }else return false;
 if(!next){
  finish_operation(Result<JsonValue>::success(JsonValue::Object{{"run",double(probe_number_)}}),op.delivery);
  return true;
 }
 // Only one leg is ever in flight. A fresh idle barrier and full correlated
 // observation set separate every pair of movements.
 op.commands=queries();
 op.commands.insert(op.commands.begin(),{"M400\n","probe_idle","Wait for planner"});
 op.commands.insert(op.commands.begin(),*next);
 op.index=0;op.wire_key.reset();op.delivery=DeliveryState::not_sent;
 return true;
}
}
