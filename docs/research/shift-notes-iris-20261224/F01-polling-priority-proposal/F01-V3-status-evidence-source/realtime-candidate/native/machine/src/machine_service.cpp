#include <smoothie_control/machine.hpp>
#include "internal/service.hpp"
#include "internal/interface_profile.hpp"
#include <algorithm>
#include <new>
#include <type_traits>

namespace smoothie_control::machine_detail {
namespace {
Result<JsonValue> failed(const std::string& code,const std::string& message){return Result<JsonValue>::failure(error(code,message));}
Result<JsonValue> value(JsonValue::Object object){return Result<JsonValue>::success(std::move(object));}
bool matches(const std::optional<RequestKey>& a,const RequestKey& b){return a&&same_key(*a,b);}
}
PortableMachineService::PortableMachineService(const MachineConfig& config,const probe::Qualification* port):probe_port_(port),config_(config),arbiter_(config.limits.max_queue_depth),telemetry_(config),decoder_(config.limits.max_receive_bytes,service_limits(config).max_line){}

Result<std::vector<MachineEffect>> PortableMachineService::dispatch(const MachineEvent& event){
 if(dispatching_)return Result<std::vector<MachineEffect>>::failure(error("reentrant_dispatch","Machine dispatch cannot be reentered"));
 if(disposed_)return Result<std::vector<MachineEffect>>::failure(error("disposed","Machine service disposed"));
 if(event.now_ms<now_||event.now_ms>9007199254740991ULL)return Result<std::vector<MachineEffect>>::failure(error("invalid_time","Events require nondecreasing safe monotonic milliseconds"));
 dispatching_=true;
 // Transactional source state: allocation/boundary failure leaves the live state unchanged.
#if defined(__cpp_exceptions)
 try {
#endif
 auto candidate=*this;auto result=candidate.dispatch_impl(event);if(result.ok)*this=std::move(candidate);dispatching_=false;return result;
#if defined(__cpp_exceptions)
 }catch(const std::bad_alloc&){dispatching_=false;return Result<std::vector<MachineEffect>>::failure(error("resource_exhausted","Unable to allocate bounded machine turn"));}
 catch(...){dispatching_=false;return Result<std::vector<MachineEffect>>::failure(error("boundary_failed","Machine boundary failed without committing turn"));}
#endif
}
Result<std::vector<MachineEffect>> PortableMachineService::dispatch_impl(const MachineEvent& event){
 bool key_valid=true;
 std::visit([&](const auto& data){using T=std::decay_t<decltype(data)>;if constexpr(std::is_same_v<T,MachineRequestEvent>)key_valid=valid_key(data.request.key);else if constexpr(!std::is_same_v<T,Tick>&&!std::is_same_v<T,Shutdown>&&!std::is_same_v<T,HostObservation>)key_valid=valid_key(data.key);},event.data);
 if(!key_valid)return Result<std::vector<MachineEffect>>::failure(error("invalid_request_key","Malformed correlation key"));
 // Stale callbacks cannot consume buffered input, advance time or submit another owner.
 bool stale_callback=false;
 std::visit([&](const auto& data){using T=std::decay_t<decltype(data)>;
  if constexpr(std::is_same_v<T,TransportData>||std::is_same_v<T,TransportResponseEvent>||std::is_same_v<T,TransportError>)stale_callback=!current_data_key(data.key);
  else if constexpr(std::is_same_v<T,TransportOpened>)stale_callback=!matches(connection_.key,data.key)||!opening_;
  else if constexpr(std::is_same_v<T,TransportClosed>)stale_callback=!matches(connection_.key,data.key);
  else if constexpr(std::is_same_v<T,TransportWriteCompleted>)stale_callback=!arbiter_.active||!matches(arbiter_.active->wire_key,data.key);
 },event.data);
 if(stale_callback){
  auto reason=error("stale_callback","Retired transport callback ignored");reason.details["profile_id"]=config_.profile.id;reason.details["parser_stage"]="retired_callback";
  std::visit([&](const auto& data){using T=std::decay_t<decltype(data)>;if constexpr(!std::is_same_v<T,MachineRequestEvent>&&!std::is_same_v<T,Tick>&&!std::is_same_v<T,Shutdown>&&!std::is_same_v<T,HostObservation>){reason.details["session_id"]=double(data.key.session_id);reason.details["request_id"]=double(data.key.request_id);}},event.data);
  return Result<std::vector<MachineEffect>>::success({Diagnostic{std::move(reason)}});
 }
 effects_.clear();dirty_=!snapshot_emitted_;now_=event.now_ms;
 std::visit([&](const auto& data){using T=std::decay_t<decltype(data)>;
  if constexpr(std::is_same_v<T,MachineRequestEvent>)request(data.request);
  else if constexpr(std::is_same_v<T,CancelRequest>)cancel(data.key);
  else if constexpr(std::is_same_v<T,TransportOpened>){if(matches(connection_.key,data.key)&&opening_){initial_greeting_=config_.profile.firmware_generation==MachineProfile::Generation::v2&&command_transport(config_.profile).kind==TransportConfig::Kind::serial;greeting_ack_pending_=false;telemetry_.snapshot.connection_state=Connection::connected;telemetry_.snapshot.machine_state="unknown";telemetry_.snapshot.session_id=connection_.session_id;dirty_=true;complete(*opening_,value({{"connected",true},{"firmware_generation",config_.profile.firmware_generation==MachineProfile::Generation::v1?"v1":"v2"}}),DeliveryState::not_sent);opening_.reset();polling_.reset(now_);if(capability(config_.profile,"query.machine_config")&&!capability(config_.profile,"query.machine_config.manual_idle")){MachineIntent discovery;discovery.kind=MachineIntent::Kind::query;discovery.query_kind="machine_config";auto encoded=serialize(config_,discovery,telemetry_.export_snapshot());if(encoded.ok)arbiter_.enqueue(operation({},std::move(encoded.value)));}}}
  else if constexpr(std::is_same_v<T,TransportData>){if(current_data_key(data.key))receive(data.bytes);}
  else if constexpr(std::is_same_v<T,TransportResponseEvent>){if(current_data_key(data.key)){if(command_transport(config_.profile).kind!=TransportConfig::Kind::websocket)fault(error("unsupported_transport","HTTP responses cannot acknowledge command stream"));else if(data.response.status!=0&&data.response.status!=101&&data.response.status!=200)fault(error("command_rejected","WebSocket channel metadata failed"));else receive(data.response.body);}}
  else if constexpr(std::is_same_v<T,TransportWriteCompleted>)receipt(data);
  else if constexpr(std::is_same_v<T,TransportClosed>){if(matches(connection_.key,data.key)){terminate_all(error("not_connected","Transport closed; delivered outcome may be unknown"));telemetry_.snapshot.interface_profile=MachineInterfaceProfile{};telemetry_.snapshot.job_listing=MachineJobListing{};telemetry_.snapshot.connection_state=Connection::disconnected;telemetry_.snapshot.machine_state="unknown";telemetry_.snapshot.job.state="unknown";telemetry_.snapshot.job.path.reset();telemetry_.snapshot.job.reported_name.reset();telemetry_.paused_by_service=false;telemetry_.stale(now_,true);decoder_.clear();dirty_=true;if(closing_)complete(*closing_,value({{"disconnected",true}}),DeliveryState::not_sent);closing_.reset();connection_.key.reset();}}
  else if constexpr(std::is_same_v<T,TransportError>){
   if(current_data_key(data.key)){
    if(arbiter_.active&&matches(arbiter_.active->wire_key,data.key))
     arbiter_.active->delivery=data.delivery_state==DeliveryState::not_sent?DeliveryState::not_sent:DeliveryState::outcome_unknown;
    const bool opening_failed=opening_&&data.delivery_state==DeliveryState::not_sent&&matches(connection_.key,data.key);
    fault(error("transport_error",opening_failed
        ?"Could not open the controller connection. No commands were sent."
        :"Transport failed; outcome must be reconciled"));
   }
  }
  else if constexpr(std::is_same_v<T,HostObservation>){auto observed=telemetry_.host_observation(data.observation,now_);if(observed.ok)dirty_=true;else effects_.emplace_back(Diagnostic{observed.error});}
  else if constexpr(std::is_same_v<T,Tick>)tick();
  else if constexpr(std::is_same_v<T,Shutdown>){terminate_all(error("canceled","Service shutdown retires pending work"));if(closing_)complete(*closing_,failed("canceled","Shutdown retired disconnect"),DeliveryState::not_sent);closing_.reset();if(connection_.key)effects_.emplace_back(CloseTransport{*connection_.key});telemetry_.snapshot.interface_profile=MachineInterfaceProfile{};telemetry_.snapshot.job_listing=MachineJobListing{};telemetry_.snapshot.connection_state=Connection::closing;telemetry_.snapshot.machine_state="unknown";telemetry_.stale(now_,true);dirty_=true;}
 },event.data);
 drain();pump();if(dirty_){
  auto snapshot=telemetry_.export_snapshot();
  if(capability(config_.profile,"query.machine_config.manual_idle")){
   auto& discovery=snapshot.capabilities["query.machine_config"];
   snapshot.capabilities["query.machine_config.manual_idle"]=discovery;
   discovery=discovery&&reported_firmware_version_&&telemetry_.configuration_read_idle();
  }
  const bool verified_build=snapshot.connection_state==Connection::connected&&
   reported_firmware_version_&&!reported_firmware_version_->empty()&&reported_firmware_version_==config_.profile.firmware_version;
  auto& coordinated=snapshot.capabilities["move_absolute_xy"];
  coordinated=coordinated&&verified_build;
  if(capability(config_.profile,"jog.extruder")){
   snapshot.capabilities["jog.extruder.verified"]=verified_build;
   snapshot.capabilities["jog.extruder.ready"]=verified_build&&filament_ready(config_.profile,snapshot);
  }
  if(capability(config_.profile,"jog.rotary")){
   auto& rotary=snapshot.capabilities["jog.rotary"];
   rotary=rotary&&verified_build;
  }
  if(probe_port_)project_probe(snapshot);
  effects_.emplace_back(SnapshotChanged{std::move(snapshot)});snapshot_emitted_=true;
 }if(effects_.size()>service_limits(config_).max_effects)return Result<std::vector<MachineEffect>>::failure(error("resource_exhausted","Effect turn exceeds reserved capacity"));return Result<std::vector<MachineEffect>>::success(std::move(effects_));
}
void PortableMachineService::dispose(){if(disposed_)return;disposed_=true;std::deque<PendingOperation>().swap(arbiter_.queue);arbiter_.active.reset();decoder_.release();connection_.key.reset();std::deque<RequestKey>().swap(terminal_);opening_.reset();closing_.reset();std::vector<MachineEffect>().swap(effects_);telemetry_.release_observations();}
bool PortableMachineService::terminal(const RequestKey& key)const{for(const auto& item:terminal_)if(same_key(item,key))return true;return false;}
void PortableMachineService::complete(const MachineRequest& request,Result<JsonValue> result,DeliveryState delivery,std::optional<std::string> meaning){
 if(terminal(request.key))return;
 terminal_.push_back(request.key);
 if(terminal_.size()>config_.limits.max_queue_depth*16)terminal_.pop_front();
 effects_.emplace_back(MachineRequestCompleted{request.key,std::move(result),delivery,std::move(meaning)});
}
void PortableMachineService::request(const MachineRequest& request){
 auto bounded=validate_request(request);if(!bounded.ok){complete(request,Result<JsonValue>::failure(bounded.error),DeliveryState::not_sent);return;}
 bool duplicate=matches(connection_.key,request.key)||terminal(request.key)||(opening_&&same_key(opening_->key,request.key))||(closing_&&same_key(closing_->key,request.key));
 const auto check=[&](const PendingOperation& op){return (op.parent&&same_key(op.parent->key,request.key))||matches(op.wire_key,request.key);};
 if(arbiter_.active)duplicate=duplicate||check(*arbiter_.active);
 for(const auto& op:arbiter_.queue)duplicate=duplicate||check(op);
 if(duplicate){effects_.emplace_back(Diagnostic{error("duplicate_request","Duplicate outstanding or terminal key dropped")});return;}
 auto authority=authorize(config_,request,now_);if(!authority.ok){complete(request,Result<JsonValue>::failure(authority.error),DeliveryState::not_sent);return;}
 using K=MachineIntent::Kind;const auto& intent=request.intent;
 if(intent.kind==K::query&&(intent.query_kind=="profile"||intent.query_kind=="capabilities")){complete(request,Result<JsonValue>::success(configuration_result(config_,telemetry_.snapshot,telemetry_.snapshot.connection_state==Connection::connected?reported_firmware_version_:std::nullopt)),DeliveryState::not_sent);return;}
 if(intent.kind==K::connect){
  auto state=telemetry_.snapshot.connection_state;if(state!=Connection::disconnected&&state!=Connection::error){complete(request,failed("busy","Connection already active or transitioning"),DeliveryState::not_sent);return;}
  auto profile=resolve_profile(config_.profile);if(!profile.ok){complete(request,Result<JsonValue>::failure(profile.error),DeliveryState::not_sent);return;}
  if(connection_.key){complete(request,failed("busy","Wait for old channel closure before reconnect"),DeliveryState::not_sent);return;}
  opening_=request; // Parent reservation participates in channel collision recovery.
  auto key=connection_.begin();if(key&&(same_key(*key,request.key)||terminal(*key))){key=allocate_wire_key();connection_.key=key;}if(!key){opening_.reset();connection_.key.reset();complete(request,failed("resource_exhausted","Connection identifiers exhausted"),DeliveryState::not_sent);return;}
  reported_firmware_version_.reset();
  decoder_.clear();telemetry_.snapshot.interface_profile=MachineInterfaceProfile{};telemetry_.snapshot.job_listing=MachineJobListing{};telemetry_.retire_playback();transition_started_=now_;telemetry_.snapshot.session_id=key->session_id;telemetry_.snapshot.connection_state=Connection::connecting;telemetry_.snapshot.machine_state="unknown";dirty_=true;effects_.emplace_back(OpenTransport{*key,command_transport(config_.profile)});return;
 }
 if(intent.kind==K::disconnect){
  if(closing_){complete(request,failed("busy","Disconnect already pending"),DeliveryState::not_sent);return;}
  terminate_all(error("not_connected","Explicit disconnect retired operations"));if(!connection_.key){complete(request,value({{"disconnected",true}}),DeliveryState::not_sent);return;}
  closing_=request;transition_started_=now_;telemetry_.snapshot.interface_profile=MachineInterfaceProfile{};telemetry_.snapshot.job_listing=MachineJobListing{};telemetry_.snapshot.connection_state=Connection::closing;telemetry_.snapshot.machine_state="unknown";telemetry_.stale(now_,true);dirty_=true;effects_.emplace_back(CloseTransport{*connection_.key});return;
 }
 if(telemetry_.snapshot.connection_state!=Connection::connected){complete(request,failed("not_connected","No live command channel"),DeliveryState::not_sent);return;}
 dirty_=telemetry_.stale(now_)||dirty_;
 if(telemetry_.blocks_playback_action(intent.kind)){
  complete(request,failed("busy","Refresh file playback before changing the job or machine position"),DeliveryState::not_sent);return;
 }
 if(tool_hold_.blocks(intent)){
  complete(request,failed("invalid_state","Tool breakage hold. Recheck the affected slot."),DeliveryState::not_sent);return;
 }
 if(intent.kind==K::probe_cycle){request_probe(request);return;}
 const auto is_cycle=[](const PendingOperation& op){return op.parent&&op.parent->intent.kind==K::probe_cycle;};
 const bool checking=(arbiter_.active&&is_cycle(*arbiter_.active))||
                     std::any_of(arbiter_.queue.begin(),arbiter_.queue.end(),is_cycle);
 if(checking||pickup_.occupied()||(probe_session_&&probe_session_->occupied())){
  // The alarm overlay blocks Discard. Permit its separately authorized
  // reset after the cycle has ended, invalidating any pending review.
  const bool recovering=intent.kind==K::unlock&&!checking&&!pickup_.moving()&&
      (!probe_session_||!probe_session_->active())&&telemetry_.snapshot.machine_state=="Alarm";
  if(intent.kind==K::stop||recovering){
   pickup_.interrupt();
   if(probe_session_&&probe_session_->occupied()){edit_probe().interrupt();dirty_=true;}
  }
  else if(intent.kind!=K::refresh_status&&intent.kind!=K::query){
   complete(request,failed("busy","Discard the probe review first"),DeliveryState::not_sent);return;
  }else if(intent.kind==K::query&&intent.query_kind=="machine_config"){
   complete(request,failed("busy","Probe session owns the active configuration"),DeliveryState::not_sent);return;
  }
 }
 if(intent.kind==K::refresh_status){
  auto queries=query_kinds();if(queries.empty()){complete(request,failed("unsupported_operation","No configured telemetry queries"),DeliveryState::not_sent);return;}std::vector<WireCommand> commands;
  for(const auto& query:queries){if(commands.size()>=service_limits(config_).max_commands)break;MachineIntent q;q.kind=K::query;q.query_kind=query;auto encoded=serialize(config_,q,telemetry_.export_snapshot());if(encoded.ok&&commands.size()+encoded.value.size()<=service_limits(config_).max_commands)for(auto& cmd:encoded.value)commands.push_back(std::move(cmd));}
  if(commands.empty()){complete(request,failed("out_of_range","No complete query fits command budget"),DeliveryState::not_sent);return;}
  if(!arbiter_.enqueue(operation(request,std::move(commands))))complete(request,failed("queue_full","Machine operation queue full"),DeliveryState::not_sent);
  return;
 }
 if(intent.kind==K::query&&intent.query_kind=="machine_config"&&arbiter_.has_query("machine_config")){complete(request,failed("busy","Configuration read is already pending"),DeliveryState::not_sent);return;}
 if(intent.kind==K::query&&intent.query_kind=="status"&&arbiter_.has_query("status")){
  complete(request,value({{"already_pending",true}}),DeliveryState::not_sent);return;
 }
 auto encoded=serialize(config_,intent,telemetry_.export_snapshot(),reported_firmware_version_);if(!encoded.ok){complete(request,Result<JsonValue>::failure(encoded.error),DeliveryState::not_sent);return;}
 if(intent.kind==K::job_list){telemetry_.snapshot.job_listing=MachineJobListing{};dirty_=true;}
 if(intent.kind==K::stop){if(config_.profile.firmware_generation==MachineProfile::Generation::v2&&arbiter_.active){const auto delivery=arbiter_.active->delivery;const bool handed=arbiter_.active->wire_key.has_value();finish_operation(failed(handed?"outcome_unknown":"canceled","Operation preempted by evidenced V2 control-X halt"),delivery);decoder_.clear();}if(arbiter_.active)arbiter_.active->preempted=true;for(const auto& op:arbiter_.queue)if(op.parent)complete(*op.parent,failed("canceled","Unsent operation preempted by software stop"),DeliveryState::not_sent);
 arbiter_.queue.clear();}
 auto pending=operation(request,std::move(encoded.value));
 if(intent.kind==K::set_work_offset&&!intent.zero_axes.empty()){
  pending.origin_context=telemetry_.origin_context();
  if(!pending.origin_context){
   complete(request,failed("invalid_state","Check units and active work system before zeroing"),DeliveryState::not_sent);
   return;
  }
 }
 if(intent.kind==K::job_pause||intent.kind==K::job_resume||intent.kind==K::job_start||intent.kind==K::job_cancel)
  pending.playback_revision=telemetry_.playback_revision;
 if(intent.kind==K::job_pause||intent.kind==K::job_resume)pending.playback_path=telemetry_.snapshot.job.path?telemetry_.snapshot.job.path:telemetry_.snapshot.job.reported_name;
 if((intent.kind==K::job_start||intent.kind==K::job_cancel)&&intent.path.empty())pending.parent->intent.path=*telemetry_.snapshot.job.path;
 if(!arbiter_.enqueue(std::move(pending),intent.kind==K::stop))complete(request,failed("queue_full","Machine operation queue full"),DeliveryState::not_sent);
}
PendingOperation PortableMachineService::operation(std::optional<MachineRequest> parent,std::vector<WireCommand> commands){PendingOperation op;op.parent=std::move(parent);op.commands=std::move(commands);op.enqueued_at=now_;if(!op.commands.empty())op.response=ResponseAssembler(op.commands[0].response_kind,service_limits(config_).max_response,service_limits(config_).max_entries);return op;}
void PortableMachineService::pump(){
 if(telemetry_.snapshot.connection_state!=Connection::connected||decoder_.buffered()||greeting_ack_pending_)return;
 auto* op=arbiter_.take();
 if(!op||op->wire_key)return;
 if(op->preempted&&op->parent&&op->parent->intent.kind==MachineIntent::Kind::probe_cycle){
  finish_operation(failed("probe_interrupted","Unexpected contact outside search"),op->delivery);
  return;
 }
 if(op->index>=op->commands.size()){finish_operation(failed("unsupported_operation","Empty operation rejected"),DeliveryState::not_sent);return;}const auto& command=op->commands[op->index];
 auto wire_text=command.text;
 if(command.response_kind=="machine_config"&&capability(config_.profile,"query.machine_config.manual_idle")){
  dirty_=telemetry_.stale(now_)||dirty_;
  if(!op->parent||!reported_firmware_version_||!telemetry_.configuration_read_idle()){
   finish_operation(failed("busy","Verify firmware and idle playback before reading configuration"),DeliveryState::not_sent);
   return;
  }
 }
 if(command.mutating&&op->parent){
  auto authority=authorize(config_,*op->parent,now_);
  if(!authority.ok){finish_operation(Result<JsonValue>::failure(authority.error),DeliveryState::not_sent);return;}
  dirty_=telemetry_.stale(now_)||dirty_;
  if(tool_hold_.blocks(op->parent->intent)){
   finish_operation(failed("invalid_state","Tool breakage hold. Recheck the affected slot."),DeliveryState::not_sent);return;
  }
  const auto kind=op->parent->intent.kind;
  if(op->origin_context&&op->origin_context!=telemetry_.origin_context()){
   finish_operation(failed("selection_changed","Units or work system changed before zeroing"),DeliveryState::not_sent);
   return;
  }
  const auto& job=telemetry_.snapshot.job;
  if((op->playback_revision&&*op->playback_revision!=telemetry_.playback_revision)||
     ((kind==MachineIntent::Kind::job_pause||kind==MachineIntent::Kind::job_resume)&&
      op->playback_path!=(job.path?job.path:job.reported_name))){
   finish_operation(failed("selection_changed","Playback changed before handoff"),DeliveryState::not_sent);
   return;
  }
  if(telemetry_.blocks_playback_action(kind)){
   finish_operation(failed("busy","Refresh file playback before changing the job or machine position"),DeliveryState::not_sent);return;
  }
  if(kind==MachineIntent::Kind::probe_cycle){
   if(!probe_wire_valid(command)){
    finish_operation(failed("invalid_state","Probe conditions changed before handoff"),DeliveryState::not_sent);return;
   }
   // M27 precedes M119 and status, often by several ticks. Retain the
   // current query window through handoff, then start the next window.
   probe_query_at_=now_;
  }else{
  auto validated=serialize(config_,op->parent->intent,telemetry_.export_snapshot(),reported_firmware_version_);
  if(!validated.ok){finish_operation(Result<JsonValue>::failure(validated.error),DeliveryState::not_sent);return;}
  if(op->index>=validated.value.size()||!validated.value[op->index].mutating||validated.value[op->index].response_kind!=command.response_kind){
   finish_operation(failed("unsupported_operation","Command shape changed before handoff"),DeliveryState::not_sent);return;
  }
  wire_text=std::move(validated.value[op->index].text);
  }
 }
 auto key=allocate_wire_key();if(!key){finish_operation(failed("resource_exhausted","Wire identifiers exhausted"),DeliveryState::not_sent);return;}
 if(command.response_kind=="endstops"){probe_input_seen_=false;op->pending_probe={};}
 op->probe_response_seen=false;
 if(command.response_kind=="homing"){
  op->pending_homing.clear();
  telemetry_.homed.clear();
  dirty_=true;
 }
 if(op->parent&&op->parent->intent.kind==MachineIntent::Kind::probe_cycle){
  // A prior reply may share this millisecond. Retire it before collecting
  // a new frame so a partial report cannot borrow an axis or switch state.
  if(command.response_kind=="endstops")telemetry_.labels.erase("probe");
 }
 op->receipt_received=false;op->wire_key=key;op->submitted_at=now_;op->delivery=DeliveryState::outcome_unknown;op->response=ResponseAssembler(command.response_kind,service_limits(config_).max_response,service_limits(config_).max_entries,command.text,op->parent?op->parent->intent.prefix:"");
 decoder_.file_transfer(command.response_kind=="machine_config");
 if(command.response_kind=="job_list"||command.response_kind=="job_move"||command.response_kind=="job_delete"){telemetry_.snapshot.job_listing=MachineJobListing{};dirty_=true;}
 if(command.response_kind=="job_select"){
  // The Player can close the previous file before reporting a failed open.
  telemetry_.retire_playback();
  dirty_=true;
 }
 if(command.response_kind=="job_progress"||command.mutating)telemetry_.playback_idle_observed_at.reset();
 // A heater command retires the previous target even before acknowledgement.
 if(op->parent&&op->parent->intent.kind==MachineIntent::Kind::set_output&&capability(config_.profile,"jog.extruder")){
  telemetry_.temperature_targets.erase(op->parent->intent.output_id);
  dirty_=true;
 }
 if(command.response_kind=="machine_config"){telemetry_.snapshot.interface_profile=MachineInterfaceProfile{};telemetry_.snapshot.interface_profile.status="loading";telemetry_.snapshot.interface_profile.source=command.text.find("config.ini")!=std::string::npos?"/sd/config.ini":command.text.find("config.txt")!=std::string::npos?"/sd/config.txt":"/sd/config";dirty_=true;}
 if(op->parent){using K=MachineIntent::Kind;const auto kind=op->parent->intent.kind;if(kind==K::home||kind==K::jog||kind==K::probe_search||kind==K::move_absolute_xy||kind==K::job_start||kind==K::job_resume||kind==K::job_cancel||kind==K::stop||kind==K::console_command||kind==K::set_babystep||kind==K::set_work_offset){telemetry_.invalidate_motion(kind==K::jog);dirty_=true;}const char* state=kind==K::job_start?"starting":kind==K::job_pause?"pause_requested":kind==K::job_resume?"resume_requested":kind==K::job_cancel?"cancelling":nullptr;if(state){telemetry_.await_playback(now_);telemetry_.snapshot.job.state=state;dirty_=true;}
  // The arbiter owns a submitted wire command here. Retain scheduling
  // priority even if the controller reports EOF before the next free tick.
  // This is not an acknowledgement or a playback-state observation.
  if(command.mutating&&(kind==K::job_start||kind==K::job_resume)&&
     config_.profile.firmware_generation==MachineProfile::Generation::v2&&
     capability(config_.profile,"query.job_time")&&capability(config_.profile,"query.job_progress"))
    polling_.note_playback_submission();
 }
 if(command.mutating&&op->parent&&op->parent->intent.kind==MachineIntent::Kind::probe_cycle){
  telemetry_.invalidate_motion(false);
  // A pre-move M119 report cannot tell us whether the input is still
  // open after beginning a search or has released during withdrawal.
  if(command.response_kind!="probe_write"){
   telemetry_.labels.erase("probe");
   probe_input_seen_=false;
  }
  dirty_=true;
 }
 Bytes bytes(wire_text.begin(),wire_text.end());
 if(command_transport(config_.profile).kind==TransportConfig::Kind::websocket)effects_.emplace_back(WebsocketSend{*key,std::move(bytes)});else effects_.emplace_back(WriteBytes{*key,std::move(bytes)});
}
std::optional<RequestKey> PortableMachineService::allocate_wire_key(){
 for(std::size_t attempt=0;attempt<config_.limits.max_queue_depth*18+8;++attempt){auto key=connection_.allocate();if(!key)return {};bool collision=terminal(*key)||(opening_&&same_key(opening_->key,*key))||(closing_&&same_key(closing_->key,*key));if(arbiter_.active&&arbiter_.active->parent)collision=collision||same_key(arbiter_.active->parent->key,*key);for(const auto& op:arbiter_.queue)if(op.parent)collision=collision||same_key(op.parent->key,*key);if(!collision)return key;}return {};
}
bool PortableMachineService::current_data_key(const RequestKey& key)const{return matches(connection_.key,key)||(arbiter_.active&&matches(arbiter_.active->wire_key,key));}
void PortableMachineService::receive(const Bytes& bytes){if(telemetry_.snapshot.connection_state!=Connection::connected)return;auto appended=decoder_.append(bytes);if(!appended.ok)fault(appended.error);else if(!bytes.empty())last_receive_at_=now_;}
void PortableMachineService::drain(){
 if(telemetry_.snapshot.connection_state!=Connection::connected)return;
 auto decoded=decoder_.drain(32,config_.limits.max_receive_work_per_turn);
 if(!decoded.ok){fault(decoded.error);
 return;
 }
 for(const auto& line:decoded.value){
  auto* op=arbiter_.active?&*arbiter_.active:nullptr;const WireCommand* command=op&&op->wire_key&&op->index<op->commands.size()?&op->commands[op->index]:nullptr;
  // V2 USB emits this pair before dispatching commands. Never assign its ok to a query.
  if(greeting_ack_pending_){if(line!="ok"){fault(error("malformed_response","Incomplete USB welcome acknowledgement"));return;}greeting_ack_pending_=false;continue;}
  if(initial_greeting_&&!line.empty()){
   initial_greeting_=false;
   if(line=="Welcome to Smoothie"&&(!command||!command->mutating)){greeting_ack_pending_=true;continue;}
  }
  const bool realtime_opt_in=config_.profile.firmware_generation==MachineProfile::Generation::v2&&command_transport(config_.profile).kind==TransportConfig::Kind::websocket&&capability(config_.profile,"protocol.realtime_status_no_ack");
  const bool bracket_status=!line.empty()&&(line.front()=='<'||line.back()=='>');
  // Qualified V2 textual status has NO brackets. A late/unsolicited bracket
  // must not supply status evidence for a later normal query. A software halt
  // can preempt this read; consume neither old evidence nor its terminal as
  // an acknowledgement of the halt. Explicit opaque console/config/list
  // response text remains governed by their original parser contract.
  if(realtime_opt_in&&bracket_status&&(!command||command->response_kind!="status_realtime")){
   if(command&&op->parent&&op->parent->intent.kind==MachineIntent::Kind::stop)continue;
   const bool opaque=command&&(command->response_kind=="console_command"||command->response_kind=="machine_config"||command->response_kind=="job_list");
   if(!opaque){fault(error("malformed_response","Unsolicited realtime status; command stream retired"));return;}
  }
  const bool manual_config=command&&command->response_kind=="machine_config"&&capability(config_.profile,"query.machine_config.manual_idle");
  if((manual_config||!command||(command->response_kind!="job_list"&&command->response_kind!="machine_config"))&&(line=="start"||starts(line,"Welcome to Smoothie")||starts(line,"Smoothie v"))){fault(error("controller_restarted","Startup report retired command ownership"));return;}
  // Only an outstanding search or a verbose register dump can own a
  // contact. This also catches a duplicate arriving after its terminal ok.
  if(starts(line,"[PRB:")&&(pickup_.occupied()||(probe_session_&&probe_session_->occupied()))&&
     (!command||(command->response_kind!="probe_search"&&command->response_kind!="probe_sample"&&
                 command->response_kind!="work_systems"))){
   pickup_.interrupt();if(probe_session_)edit_probe().interrupt();dirty_=true;
   if(op&&op->parent&&op->parent->intent.kind==MachineIntent::Kind::probe_cycle)op->preempted=true;
  }
  // V2 ls entries have metadata prefixes; bare alarm lines cannot be filenames. M20 and config remain ambiguous.
  const bool alarm_line=(line=="!!"||line=="Entering Alarm/Halt state"||starts(line,"ok Emergency Stop Requested")||starts(line,"ALARM:")||starts(line,"error:Alarm lock"));
  if(manual_config&&alarm_line){
   // Never copy unframed configuration text into a diagnostic or accept a
   // partial profile after a possible asynchronous halt.
   telemetry_.observe("!!","",now_);
   fault(error("controller_alarm","Alarm during configuration read"));
   return;
  }
  const bool ls_alarm=command&&command->response_kind=="job_list"&&starts(command->text,"ls /sd")&&alarm_line;
  const bool idle_reported=telemetry_.playback_idle_observed_at.has_value();
  auto* contact=command&&command->response_kind=="endstops"?&op->pending_probe:nullptr;
  const bool realtime_command=command&&command->response_kind=="status_realtime";
  // The private panel confirms the write before reading. Reject an early or
  // unowned bracket, never confer status authority on it. Keep async events
  // in their established parser even when a realtime query is outstanding.
  if(realtime_command&&bracket_status&&(!realtime_opt_in||op->parent||!op->receipt_received||op->cancelled||op->preempted)){
   fault(error("malformed_response","Realtime status arrived without a confirmed current query"));return;
  }
  const bool observed=command&&(command->response_kind=="job_list"||command->response_kind=="machine_config")&&!ls_alarm?false:telemetry_.observe(line,command?command->response_kind:"",now_,contact);
  dirty_=dirty_||observed||(contact&&contact->seen);
  if(!op||!op->wire_key||!command)continue;
  // Keep the original observation time, but withhold evidence until the terminal reply.
  if(command->response_kind=="homing"&&!telemetry_.homed.empty()){
   op->pending_homing.swap(telemetry_.homed);
   telemetry_.homed.clear();
  }
  const bool probing=op->parent&&op->parent->intent.kind==MachineIntent::Kind::probe_cycle;
  const bool single_report=probing&&(command->response_kind=="homing"||command->response_kind=="status");
  if(probing&&!line.empty()&&line!="ok"){
   if(single_report){
    if(op->probe_response_seen||!observed){
     op->preempted=true;
     probe_check_failure_="Ambiguous homing or position report";
    }
    op->probe_response_seen=true;
   }
   // An idle status can coexist with paused playback. A mixed reply
   // cannot become a clearance grant by appending an idle line.
   if(command->response_kind=="job_progress"&&
      (idle_reported||(line!="Not currently playing"&&line!="Not SD printing"))){
    // Consume this command's terminal reply before releasing the channel.
    op->preempted=true;
    probe_check_failure_="Check file playback. Expected one idle report.";
   }
   if(command->response_kind=="endstops"){
    const auto at=line.find("(Probe)");
    if(at!=std::string::npos){
     const auto first=at+7,last=line.find(':',first);
     if(probe_input_seen_||last==std::string::npos||probe_route_.empty()||
        probe_route(line.substr(first,last-first))!=probe_route_)op->preempted=true;
     probe_input_seen_=true;
    }
   }
   if(command->response_kind=="work_systems"&&work_dump_.size()<=15)work_dump_.push_back(line);
   if(command->response_kind=="modal_state")modal_=modal_.empty()?line:"invalid";
  }
  auto reply=op->response.accept(line,config_.profile.firmware_generation,observed);if(!reply.terminal)continue;
  if(contact&&contact->seen&&!telemetry_.host_keys.count("probe")){
   if(contact->reading&&reply.result&&reply.result->ok&&reply.acknowledged&&!op->cancelled&&!op->preempted){
    telemetry_.labels["probe"]=std::move(*contact->reading);
    telemetry_.stale(now_);
   }else telemetry_.labels.erase("probe");
  }
  if(command->response_kind=="homing"){
   if(reply.result&&reply.result->ok&&reply.acknowledged&&!op->cancelled&&!op->preempted&&!telemetry_.alarm_active()){
    telemetry_.homed=std::move(op->pending_homing);
    telemetry_.stale(now_);
   }
   dirty_=true;
  }
  if(command->response_kind=="modal_state"&&(!reply.result||!reply.result->ok)){
   telemetry_.invalidate_modal_state();
   dirty_=true;
  }
  if(reply.result&&!reply.result->ok&&(reply.result->error.code=="receive_overflow"||realtime_command)){fault(reply.result->error);return;}
  if(command->response_kind=="job_list"&&reply.result&&reply.result->ok){
   MachineJobListing listing;listing.complete=op->response.listing_complete();
   if(op->parent&&!op->parent->intent.prefix.empty())listing.prefix=op->parent->intent.prefix;
   for(const auto& entry:op->response.listing_entries())listing.entries.push_back({entry.path,entry.kind,entry.selectable,entry.size?std::to_string(*entry.size):""});
   telemetry_.snapshot.job_listing=std::move(listing);dirty_=true;
  }
  if(command->response_kind=="machine_config"){
   decoder_.file_transfer(false);
   if(reply.result&&!reply.result->ok&&reply.result->error.code=="config_not_found"&&command->text=="cat /sd/config -d 0\n"){
    if(config_.limits.max_write_bytes<std::string("cat /sd/config.txt -d 0\n").size()){finish_operation(failed("out_of_range","Configuration fallback exceeds write bound"),op->delivery);continue;}
    op->commands[op->index].text="cat /sd/config.txt -d 0\n";op->wire_key.reset();op->delivery=DeliveryState::not_sent;continue;
   }
   if(reply.result&&reply.result->ok){
    const auto* object=std::get_if<JsonValue::Object>(&reply.result->value.data);
    if(object){auto found=object->find("config_text");if(found!=object->end())if(const auto* text=std::get_if<std::string>(&found->second.data))telemetry_.snapshot.interface_profile=parse_interface_profile(*text,config_.profile,command->text.find("config.ini")!=std::string::npos?"/sd/config.ini":command->text.find("config.txt")!=std::string::npos?"/sd/config.txt":"/sd/config",&probe_route_);}
    reply.result=telemetry_.snapshot.interface_profile.status=="error"?failed("malformed_response","Configuration contains malformed records"):Result<JsonValue>::success(interface_profile_json(telemetry_.snapshot.interface_profile));
   }else{const auto source=telemetry_.snapshot.interface_profile.source;telemetry_.snapshot.interface_profile=MachineInterfaceProfile{};telemetry_.snapshot.interface_profile.status="error";telemetry_.snapshot.interface_profile.source=source;}
   dirty_=true;
  }
  if(reply.acknowledged||(!realtime_command&&reply.result&&reply.result->ok))op->delivery=DeliveryState::acknowledged;
  if(command->response_kind=="firmware_identity"&&capability(config_.profile,"query.firmware_identity.require_match")){
   const auto* fields=reply.result&&reply.result->ok?std::get_if<JsonValue::Object>(&reply.result->value.data):nullptr;
   const auto* version=fields&&fields->count("firmware_version")?
       std::get_if<std::string>(&fields->at("firmware_version").data):nullptr;
   if(!version||*version!=config_.profile.firmware_version){
    const auto reason=reply.result&&!reply.result->ok?reply.result->error:
        error("firmware_version_mismatch","Controller firmware version differs from the saved profile");
    finish_operation(Result<JsonValue>::failure(reason),op->delivery);
    fault(reason);
    return;
   }
  }
  if(op->parent&&op->parent->intent.kind==MachineIntent::Kind::refresh_status){
   if(reply.result&&reply.result->ok){op->outcomes[command->response_kind]=JsonValue::Object{{"ok",true},{"value",telemetry_.query_result(command->response_kind)}};op->accepted_commands++;}
   else {auto reason=reply.result?reply.result->error:error("malformed_response","Missing matched query result");op->outcomes[command->response_kind]=JsonValue::Object{{"ok",false},{"error",JsonValue::Object{{"code",reason.code},{"message",reason.message}}}};}
   if(op->preempted){finish_operation(failed("canceled","Refresh tail preempted by software stop"),op->delivery);continue;}
   if(op->index+1<op->commands.size()&&!op->cancelled){op->index++;op->wire_key.reset();op->delivery=DeliveryState::not_sent;continue;}
   auto result=Result<JsonValue>::success(refresh_result(*op));const auto delivery=op->delivery;finish_operation(std::move(result),delivery,"Read-only field outcomes; no physical readiness claim");continue;
  }
  if(!reply.result||!reply.result->ok){
   const bool retire_console=op->parent&&op->parent->intent.kind==MachineIntent::Kind::console_command;
   finish_operation(reply.result?std::move(*reply.result):failed("malformed_response","Missing matched result"),op->delivery);
   if(retire_console){fault(error("console_channel_retired","Console command rejected. Verify controller input mode before reconnecting."));return;}continue;
  }
  if(probing){
   if(single_report&&!op->probe_response_seen){
    op->preempted=true;
    probe_check_failure_="Missing homing or position report";
   }
   if(op->cancelled||op->preempted){
    finish_operation(failed("canceled",probe_check_failure_?probe_check_failure_:"Probe interrupted"),op->delivery);
    continue;
   }
   if(command->response_kind=="probe_search"||command->response_kind=="probe_sample"){
    const auto* fields=std::get_if<JsonValue::Object>(&reply.result->value.data);
    clear_sample_=fields&&fields->count("clear");
    if(!clear_sample_&&probe_session_&&probe_session_->cycle().command().stage!=probe::Stage::search){
     finish_operation(failed("probe_interrupted","Unexpected contact during protected positioning"),op->delivery);
     continue;
    }
    const auto key=clear_sample_?"clear":"contact";
    const auto* point=fields&&fields->count(key)?std::get_if<JsonValue::Array>(&fields->at(key).data):nullptr;
    if(!point||point->size()!=3){finish_operation(failed("probe_contact_missing","Missing probe report"),op->delivery);continue;}
    hit_=probe::Point{};
    for(unsigned i=0;i<3;i++)(*hit_)[i]=std::get<double>((*point)[i].data);
   }
   if(op->index+1==op->commands.size()){
    if(!probe_boundary(*op))finish_operation(failed("invalid_state",probe_check_failure_?probe_check_failure_:"Probing stopped. Check input, pose, limits and work frame"),op->delivery);
    continue;
   }
  }
  // No firmware query reports an output back: the accepted command is the only evidence of its state.
  if(command->response_kind=="set_output"&&op->parent&&op->parent->intent.kind==MachineIntent::Kind::set_output){
   const auto& sent=op->parent->intent;auto found=telemetry_.snapshot.outputs.try_emplace(sent.output_id).first;
   found->second.value=sent.value;found->second.unit=sent.unit;found->second.observed_at=now_;found->second.validity=Measurement::Validity::known;dirty_=true;
  }
  op->accepted_commands++;if(op->preempted&&op->index+1<op->commands.size()){finish_operation(failed("canceled","Unsent compound tail preempted by software stop"),op->delivery);continue;}if(op->index+1<op->commands.size()&&!op->cancelled){op->index++;op->wire_key.reset();op->delivery=DeliveryState::not_sent;continue;}
  if(op->parent){const auto& intent=op->parent->intent;using K=MachineIntent::Kind;
   if(intent.kind==K::job_select){
    if(telemetry_.alarm_active()){
     finish_operation(failed("selection_unconfirmed","Alarm during file selection"),op->delivery);
     continue;
    }
    auto path=board_path(intent.path);
    const auto* evidence=std::get_if<JsonValue::Object>(&reply.result->value.data);
    const auto expected_bytes=op->parent->expected_opened_bytes;
    const std::string* reported_path=nullptr;
    const double* reported_bytes=nullptr;
    if(evidence){
     const auto opened=evidence->find("opened_path");
     if(opened!=evidence->end()){
      reported_path=std::get_if<std::string>(&opened->second.data);
      if(!path.ok||!reported_path||*reported_path!=path.value.relative){
       finish_operation(failed("malformed_response","Controller opened a different file than requested"),op->delivery);
       continue;
      }
     }
     const auto size=evidence->find("opened_bytes");
     if(size!=evidence->end())reported_bytes=std::get_if<double>(&size->second.data);
    }
    if(expected_bytes&&(!reported_path||!reported_bytes||*reported_bytes!=static_cast<double>(*expected_bytes))){
     finish_operation(failed("malformed_response","Controller did not confirm the reviewed file and size"),op->delivery);
     continue;
    }
    if(path.ok){telemetry_.snapshot.job.state="selected";telemetry_.snapshot.job.path=path.value.absolute;}
    if(path.ok&&reported_bytes){
     auto& total=telemetry_.job_total.emplace();
     total.value=*reported_bytes;total.unit="byte";total.observed_at=now_;
     total.validity=Measurement::Validity::known;
    }
    telemetry_.paused_by_service=false;dirty_=true;
   }
   if(intent.kind==K::job_pause&&op->playback_revision==telemetry_.playback_revision&&
      telemetry_.snapshot.job.state=="pause_requested")telemetry_.paused_by_service=true;
   if(intent.kind==K::job_start||intent.kind==K::job_resume)telemetry_.paused_by_service=false;
   if((intent.kind==K::job_cancel&&op->playback_revision==telemetry_.playback_revision)||intent.kind==K::console_command){
    telemetry_.retire_playback();
    if(intent.kind==K::job_cancel&&config_.profile.firmware_generation==MachineProfile::Generation::v2){
     telemetry_.snapshot.job.state="cancelling";telemetry_.await_playback(now_);
    }
    telemetry_.snapshot.machine_state="unknown";dirty_=true;
   }
  }
  const bool retire_stop=op->parent&&op->parent->intent.kind==MachineIntent::Kind::stop;const bool retire_console=op->parent&&op->parent->intent.kind==MachineIntent::Kind::console_command;auto result=std::move(*reply.result);if(command->response_kind=="modal_state"||command->response_kind=="status"||command->response_kind=="position"||command->response_kind=="temperature"||command->response_kind=="endstops"||command->response_kind=="homing"||command->response_kind=="job_progress"||command->response_kind=="job_time")result=Result<JsonValue>::success(telemetry_.query_result(command->response_kind));
  auto meaning=command->meaning;const auto delivery=op->delivery;finish_operation(std::move(result),delivery,std::move(meaning));if(retire_stop){fault(error("stop_channel_retired","Software halt reported; old reply tail retired before reconnect"));return;}if(retire_console){fault(error("console_channel_retired","Console request finished. Verify controller input mode before reconnecting."));return;}
 }
}
JsonValue PortableMachineService::refresh_result(const PendingOperation& op)const{
 JsonValue::Array requested,unsupported,skipped;bool partial=false;
 for(const auto& command:op.commands)requested.emplace_back(command.response_kind);
 for(const auto& kind:{"status","position","temperature","endstops","homing","job_progress","job_time"}){if(!capability(config_.profile,std::string("query.")+kind)){unsupported.emplace_back(kind);partial=true;continue;}bool included=false;for(const auto& command:op.commands)included=included||command.response_kind==kind;if(!included){skipped.emplace_back(kind);partial=true;}}
 for(const auto& field:op.outcomes){const auto* object=std::get_if<JsonValue::Object>(&field.second.data);if(!object)continue;auto found=object->find("ok");if(found!=object->end()){const auto* ok=std::get_if<bool>(&found->second.data);if(ok&&!*ok)partial=true;}}
 return JsonValue::Object{{"requested",std::move(requested)},{"fields",op.outcomes},{"unsupported",std::move(unsupported)},{"skipped",std::move(skipped)},{"observed_commands",double(op.accepted_commands)},{"partial",partial}};
}
void PortableMachineService::receipt(const TransportWriteCompleted& event){
 auto* op=arbiter_.active?&*arbiter_.active:nullptr;if(!op||!matches(op->wire_key,event.key)||op->index>=op->commands.size())return;
 auto accepted=write_receipt(op->commands[op->index].text.size(),event.accepted_bytes,event.delivery_state);if(!accepted.ok){fault(accepted.error);return;}op->receipt_received=true;op->delivery=accepted.value;
 if(accepted.value!=DeliveryState::sent_unacknowledged)fault(error(accepted.value==DeliveryState::not_sent?"transport_error":"outcome_unknown","Incomplete command write; session retired without replay"));
}
void PortableMachineService::cancel(const RequestKey& key){
 for(auto it=arbiter_.queue.begin();it!=arbiter_.queue.end();++it)if(it->parent&&same_key(it->parent->key,key)){complete(*it->parent,failed("canceled","Queued operation cancelled before delivery"),DeliveryState::not_sent);arbiter_.queue.erase(it);return;}
 auto* active=arbiter_.active?&*arbiter_.active:nullptr;if(active&&active->parent&&same_key(active->parent->key,key)&&!active->cancelled){active->cancelled=true;complete(*active->parent,failed(active->wire_key?"outcome_unknown":"canceled",active->wire_key?"Cancellation cannot reverse submitted machine command":"Unsent operation cancelled"),active->delivery);if(!active->wire_key)finish_operation(failed("canceled","Unsent operation cancelled"),DeliveryState::not_sent);}
 // Cancelling the parent cannot retract a channel close already handed to the platform.
 if(closing_&&same_key(closing_->key,key)){complete(*closing_,failed("canceled","Disconnect wait cancelled; transport closure continues"),DeliveryState::not_sent);closing_.reset();}
 if(opening_&&same_key(opening_->key,key)){complete(*opening_,failed("canceled","Connection attempt cancelled"),DeliveryState::not_sent);opening_.reset();if(connection_.key)effects_.emplace_back(CloseTransport{*connection_.key});telemetry_.snapshot.interface_profile=MachineInterfaceProfile{};telemetry_.snapshot.job_listing=MachineJobListing{};telemetry_.snapshot.connection_state=Connection::closing;transition_started_=now_;dirty_=true;}
}
void PortableMachineService::finish_operation(Result<JsonValue> result,DeliveryState delivery,std::optional<std::string> meaning){
 if(!arbiter_.active)return;
 auto& op=*arbiter_.active;
 if(op.parent&&op.parent->intent.kind==MachineIntent::Kind::probe_cycle){
  if(!result.ok)pickup_.interrupt();
  if(!result.ok&&probe_session_&&probe_session_->occupied())edit_probe().interrupt();
  hit_.reset();clear_sample_=false;modal_.clear();work_dump_.clear();probe_readback_=false;dirty_=true;
 }
 if(probe_port_&&op.index<op.commands.size()&&op.commands[op.index].response_kind=="machine_config"){
  // A configuration read invalidates the previous build evidence. A
  // separate transaction keeps its reply out of the config file body.
  reported_firmware_version_.reset();
  dirty_=true;
  if(result.ok&&!op.cancelled&&!op.preempted&&telemetry_.snapshot.interface_profile.probe&&
     capability(config_.profile,"query.firmware_identity")&&!arbiter_.has_query("firmware_identity")){
   MachineIntent identify;
   identify.kind=MachineIntent::Kind::query;
   identify.query_kind="firmware_identity";
   auto encoded=serialize(config_,identify,telemetry_.export_snapshot());
   if(encoded.ok)arbiter_.enqueue(operation({},std::move(encoded.value)));
  }
 }
 if(op.index<op.commands.size()&&op.commands[op.index].response_kind=="firmware_identity"){
  reported_firmware_version_.reset();
  dirty_=true;
  if(result.ok&&!op.cancelled){
   if(const auto* fields=std::get_if<JsonValue::Object>(&result.value.data)){
    auto found=fields->find("firmware_version");
    if(found!=fields->end())if(const auto* version=std::get_if<std::string>(&found->second.data))reported_firmware_version_=*version;
   }
  }
 }
 if(!result.ok&&op.index<op.commands.size()&&op.commands[op.index].response_kind=="machine_config"){telemetry_.snapshot.interface_profile.status="error";dirty_=true;}if(!result.ok&&op.accepted_commands>0){result.error.details["accepted_commands"]=double(op.accepted_commands);result.error.details["partial"]=true;result.error.details["fields"]=op.outcomes;}
 if(op.parent&&!op.cancelled)complete(*op.parent,std::move(result),delivery,std::move(meaning));
 arbiter_.active.reset();
}
void PortableMachineService::terminate_all(const ScError& reason){
 pickup_={};probe_session_.reset();probe_check_failure_=nullptr;probe_route_.clear();probe_input_seen_=false;
 if(arbiter_.active){const bool handed=arbiter_.active->wire_key.has_value();
 const auto delivery=arbiter_.active->delivery;
 finish_operation(Result<JsonValue>::failure(handed&&delivery!=DeliveryState::not_sent?error("outcome_unknown","Connection retired after command submission"):reason),handed?delivery:DeliveryState::not_sent);
 }
 for(const auto& op:arbiter_.queue)if(op.parent)complete(*op.parent,Result<JsonValue>::failure(reason),DeliveryState::not_sent);
 arbiter_.queue.clear();
 if(opening_)complete(*opening_,Result<JsonValue>::failure(reason),DeliveryState::not_sent);
 opening_.reset();
}
void PortableMachineService::fault(const ScError& reason){
 auto diagnostic=reason;const auto* active=arbiter_.active?&*arbiter_.active:nullptr;
 diagnostic.details["profile_id"]=config_.profile.id;diagnostic.details["session_id"]=double(connection_.session_id);diagnostic.details["request_id"]=active&&active->parent?JsonValue(double(active->parent->key.request_id)):JsonValue(nullptr);diagnostic.details["wire_request_id"]=active&&active->wire_key?JsonValue(double(active->wire_key->request_id)):JsonValue(nullptr);diagnostic.details["operation"]=active&&active->index<active->commands.size()?active->commands[active->index].response_kind:"channel";diagnostic.details["parser_stage"]=active&&active->index<active->commands.size()?active->commands[active->index].response_kind:"channel";diagnostic.details["pending_operations"]=double(arbiter_.queue.size()+(active?1:0));diagnostic.details["max_response_bytes"]=double(service_limits(config_).max_response);
 terminate_all(reason);if(closing_)complete(*closing_,Result<JsonValue>::failure(reason),DeliveryState::not_sent);closing_.reset();decoder_.clear();if(connection_.key)effects_.emplace_back(CloseTransport{*connection_.key});telemetry_.snapshot.interface_profile=MachineInterfaceProfile{};telemetry_.snapshot.job_listing=MachineJobListing{};telemetry_.snapshot.connection_state=Connection::error;telemetry_.snapshot.machine_state="unknown";telemetry_.snapshot.job.state="unknown";telemetry_.snapshot.job.path.reset();telemetry_.snapshot.job.reported_name.reset();telemetry_.paused_by_service=false;telemetry_.stale(now_,true);dirty_=true;effects_.emplace_back(Diagnostic{std::move(diagnostic)});
}
std::vector<std::string> PortableMachineService::query_kinds()const{
 // V2 Dispatcher rejects G28.6 and M27 while halted. Their lock replies
 // obscure the original alarm and invalidate operator confirmation.
 const bool halted=config_.profile.firmware_generation==MachineProfile::Generation::v2&&telemetry_.alarm_active();
 std::vector<std::string> queries;
 for(const std::string query:{"status","position","temperature","endstops","homing","job_progress","job_time"}){
  if(halted&&(query=="homing"||query=="job_progress"))continue;
  if(capability(config_.profile,"query."+query))queries.push_back(query);
 }
 return queries;
}
void PortableMachineService::tick(){
 if(greeting_ack_pending_&&now_-last_receive_at_>=config_.limits.read_timeout_ms){fault(error("deadline_expired","USB welcome acknowledgement deadline expired"));return;}
 dirty_=telemetry_.stale(now_)||dirty_;if(decoder_.buffered()&&now_-last_receive_at_>=config_.limits.read_timeout_ms){fault(error("deadline_expired","Incomplete reply fragment deadline expired"));return;}if((telemetry_.snapshot.connection_state==Connection::connecting||telemetry_.snapshot.connection_state==Connection::closing)&&now_-transition_started_>=config_.limits.connect_timeout_ms){fault(error("deadline_expired","Connection transition deadline expired"));return;}
 if(arbiter_.active&&arbiter_.active->wire_key&&!arbiter_.active->receipt_received&&now_-arbiter_.active->submitted_at>=config_.limits.write_timeout_ms){fault(error("deadline_expired","Write receipt deadline expired; unknown delivery, no replay"));return;}
 if(arbiter_.active&&arbiter_.active->wire_key&&now_-arbiter_.active->submitted_at>=(arbiter_.active->commands[arbiter_.active->index].response_kind=="machine_config"?std::max<std::uint64_t>(15000,config_.limits.read_timeout_ms):config_.limits.read_timeout_ms)){fault(error("deadline_expired","Response deadline expired; no replay"));
 return;
 }
 for(auto it=arbiter_.queue.begin();it!=arbiter_.queue.end();){if(now_-it->enqueued_at>=config_.limits.read_timeout_ms){if(it->parent)complete(*it->parent,failed("deadline_expired","Queued request expired before delivery"),DeliveryState::not_sent);it=arbiter_.queue.erase(it);}else ++it;}
 if(telemetry_.snapshot.connection_state!=Connection::connected||!arbiter_.queue.empty()||arbiter_.active)return;
 const auto& state=telemetry_.snapshot.machine_state;const bool running=telemetry_.snapshot.job.state=="running"||state=="Run"||state=="Home"||state=="Jog"||state=="Hold"||starts(state,"Run:")||starts(state,"Home:")||starts(state,"Jog:")||starts(state,"Hold:");auto interval=running?config_.telemetry_policy.running_poll_interval_ms:config_.telemetry_policy.idle_poll_interval_ms;const auto& playback=telemetry_.snapshot.job.state;
 const bool supported=config_.profile.firmware_generation==MachineProfile::Generation::v2&&capability(config_.profile,"query.job_time")&&capability(config_.profile,"query.job_progress");
 const bool playback_pending=telemetry_.playback_disputed||playback=="starting"||playback=="running"||playback=="pause_requested"||playback=="paused"||playback=="resume_requested"||playback=="suspended"||playback=="cancelling";
 // stale(now_) above retires expired status and idle observations. Requiring
 // both positive fresh observations avoids inferring idle from Not playing.
 const bool realtime=supported&&command_transport(config_.profile).kind==TransportConfig::Kind::websocket&&capability(config_.profile,"query.status")&&capability(config_.profile,"protocol.realtime_status_no_ack");
 const auto kinds=polling_.automatic_queries(query_kinds(),supported,playback_pending,telemetry_.configuration_read_idle(),telemetry_.alarm_active(),realtime);
 auto poll_interval=interval.value_or(config_.telemetry_policy.poll_interval_ms);
 // One slot per poll: a full rotation through every query kind must fit inside the stale window, or the oldest readings (status included) expire between polls.
 if(poll_interval!=0){poll_interval=std::min<std::uint64_t>(poll_interval,std::max<std::uint64_t>(100,config_.telemetry_policy.stale_after_ms/(kinds.size()+1)));}
 auto query=polling_.due(now_,poll_interval,kinds);if(!query||arbiter_.has_query(*query))return;
 const bool realtime_query=*query=="status_realtime";
 if(realtime_query&&!realtime)return;
 MachineIntent intent;intent.kind=MachineIntent::Kind::query;intent.query_kind=realtime_query?"status":*query;
 auto command=serialize(config_,intent,telemetry_.export_snapshot(),reported_firmware_version_);
 if(command.ok){
  // Resolve and validate the ordinary typed status capability first. Only the
  // internal automatic slot may use the qualified no-ACK state-only command;
  // it never becomes an explicit user action or coordinate authority.
  if(realtime_query)command.value={WireCommand{"?","status_realtime","Observed machine mode only; no coordinate authority",false}};
  arbiter_.enqueue(operation({},std::move(command.value)));
 }
}
}
namespace smoothie_control {
Result<std::unique_ptr<MachineService>> create_machine_service(const MachineConfig& config){
 return create_machine_service(config,nullptr);
}
Result<std::unique_ptr<MachineService>> create_machine_service(const MachineConfig& config,const probe::Qualification* port){
#if defined(__cpp_exceptions)
 try {
#endif
 auto valid=machine_detail::validate_config(config);if(!valid.ok)return Result<std::unique_ptr<MachineService>>::failure(valid.error);
 std::unique_ptr<MachineService> service(new(std::nothrow) machine_detail::PortableMachineService(config,port));if(!service)return Result<std::unique_ptr<MachineService>>::failure(machine_detail::error("resource_exhausted","Unable to allocate machine service"));return Result<std::unique_ptr<MachineService>>::success(std::move(service));
#if defined(__cpp_exceptions)
 }catch(const std::bad_alloc&){return Result<std::unique_ptr<MachineService>>::failure(machine_detail::error("resource_exhausted","Unable to allocate bounded machine state"));}
#endif
}
}
