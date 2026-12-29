#pragma once
#include "protocol.hpp"
#include "probe_tool_hold.hpp"
#include <smoothie_control/probe_port.hpp>
#include <deque>
#include <set>

namespace smoothie_control::machine_detail {
using Connection = MachineSnapshot::ConnectionState;
using Validity = Measurement::Validity;
bool capability(const MachineProfile&,const std::string&);
bool valid_key(const RequestKey&);
bool same_key(const RequestKey&,const RequestKey&);
struct ServiceLimits {std::size_t max_line,max_response,max_entries,max_fields,max_effects,max_commands,max_axes,max_outputs,max_errors;};
ServiceLimits service_limits(const MachineConfig&);
struct AxisModel {std::string id,wire_axis,unit;};
struct OutputModel {std::string id,kind,unit;bool readable=false,writable=false;double min=0,max=0;};
struct OutputDialect {double scale,ceiling;};
std::optional<OutputDialect> output_dialect(const MachineProfile&,const OutputMapping&);
const OutputMapping* filament_hotend(const MachineProfile&);
bool filament_ready(const MachineProfile&,const MachineSnapshot&);
bool probe_motion_ready(const MachineSnapshot&);
struct MachineModels {std::vector<AxisModel> axes;std::vector<OutputModel> outputs;};
MachineModels machine_models(const MachineProfile&);
JsonValue configuration_result(const MachineConfig&,const MachineSnapshot&,const std::optional<std::string>&);
TransportConfig command_transport(const MachineProfile&);
Result<void> validate_config(const MachineConfig&);
Result<void> validate_request(const MachineRequest&);
Result<void> authorize(const MachineConfig&,const MachineRequest&,std::uint64_t);
Result<DeliveryState> write_receipt(std::size_t expected,std::size_t accepted,DeliveryState);
DeliveryState interrupted_delivery(DeliveryState);
std::map<std::string,bool> effective_capabilities(const MachineProfile&);

struct ConnectionState {
 U32 session_id=0,request_id=0x80000000;std::optional<RequestKey> key;
 std::optional<RequestKey> begin();std::optional<RequestKey> allocate();
};
struct LabelField {JsonValue value;std::uint64_t observed_at=0;Validity validity=Validity::known;};
// An M119 response may span several transport reads. Only one probe
// marker can supply evidence, and only after the terminal acknowledgement.
struct ProbeInputReply {
 bool seen=false;
 std::optional<LabelField> reading;
};
struct PendingOperation {
 std::optional<std::pair<std::string,double>> origin_context;
 std::optional<std::string> playback_path;
 std::optional<std::uint64_t> playback_revision;
 std::optional<MachineRequest> parent;std::vector<WireCommand> commands;std::uint64_t enqueued_at=0,submitted_at=0;
 std::size_t index=0,accepted_commands=0;std::optional<RequestKey> wire_key;DeliveryState delivery=DeliveryState::not_sent;
 JsonValue::Object outcomes;
 std::map<std::string,Measurement> pending_homing;
 ProbeInputReply pending_probe;
 bool cancelled=false,preempted=false,receipt_received=false,probe_response_seen=false;ResponseAssembler response;
};
class CommandArbiter {
 std::size_t capacity_;
public:
 std::deque<PendingOperation> queue;std::optional<PendingOperation> active;
 explicit CommandArbiter(std::size_t capacity):capacity_(capacity){}
 bool enqueue(PendingOperation,bool priority=false);PendingOperation* take();bool has_query(const std::string&) const;
};
class PollingScheduler {
 std::uint64_t last_poll_=0;std::size_t cursor_=0;
 bool unresolved_playback_=false,prioritized_playback_=false;
public:
 std::optional<std::string> due(std::uint64_t now,std::uint64_t interval,const std::vector<std::string>& queries);
 // Automatic scheduling only: preserve explicit query/refresh eligibility.
 std::vector<std::string> automatic_queries(const std::vector<std::string>& eligible,bool supported,bool playback_pending,bool fresh_idle,bool halted,bool realtime_status=false);
 // Record actual typed playback submission before its ACK or asynchronous
 // completion can clear the transient job state before the next tick.
 void note_playback_submission(){unresolved_playback_=true;}
 void reset(std::uint64_t now){last_poll_=now;cursor_=0;unresolved_playback_=false;prioritized_playback_=false;}
};
class TelemetryStore {
 std::optional<std::string> reported_firmware_version_;
 void retire_alarm_evidence();
 MachineConfig config_;
 void set_extra(const std::string&,double,const std::string&,std::uint64_t);
 Measurement coordinate(double,const std::string&,const std::string&,bool,std::uint64_t) const;
public:
 std::map<std::string,Measurement> extras;std::map<std::string,LabelField> labels;std::set<std::string> host_keys;std::vector<std::string> fan_order;
 Result<void> host_observation(const JsonValue&,std::uint64_t);
 std::map<std::string,Measurement> machine_axes,homed,endstops,temperature_targets;std::optional<Measurement> job_total;std::optional<std::string> length_mode;std::optional<std::uint64_t> length_mode_at;
 MachineSnapshot snapshot;std::optional<std::uint64_t> status_observed_at, playback_idle_observed_at;bool paused_by_service=false;bool own_jog_active=false;
 explicit TelemetryStore(const MachineConfig&);
 std::uint64_t playback_revision=0;
 void retire_playback();
 void invalidate_modal_state();
 std::optional<std::pair<std::string,double>> origin_context() const;
 // A request without an observation can expire, but cannot refresh earlier evidence.
 std::optional<std::uint64_t> playback_freshness_origin;
 void await_playback(std::uint64_t now){
  if(!playback_freshness_origin)playback_freshness_origin=now;
 }
 bool playback_disputed=false;
 bool alarm_active() const;
 bool configuration_read_idle() const;
 bool blocks_playback_action(MachineIntent::Kind) const;
 bool stale(std::uint64_t now,bool force=false);
 void invalidate_motion(bool own_jog=false);
 void release_observations();
 bool observe(const std::string&,const std::string& kind,std::uint64_t now,ProbeInputReply* probe_reply=nullptr);
 JsonValue query_result(const std::string&) const;
 MachineSnapshot export_snapshot() const;
};

class PortableMachineService final:public MachineService {
 const probe::Qualification* probe_port_=nullptr;
 std::shared_ptr<probe::Session> probe_session_;
 std::vector<std::string> work_dump_;
 std::string modal_,probe_route_;
 bool probe_input_seen_=false;
 std::optional<probe::Point> hit_;
 bool clear_sample_=false,probe_readback_=false;
 probe::Pickup pickup_;
 ProbeToolHold tool_hold_;
 bool pickup_enabled(const MachineSnapshot&)const;
 bool pickup_boundary(PendingOperation&,const MachineSnapshot&);
 U32 probe_number_=0;
 std::uint64_t probe_query_at_=0;
 bool probe_enabled(const MachineSnapshot&) const;
 bool probe_channel_available() const;
 void project_probe(MachineSnapshot&) const;
 void request_probe(const MachineRequest&);
 // Static operator guidance for the last rejected observation in this run.
 const char* probe_check_failure_=nullptr;
 bool controller_probe_current() const;
 bool probe_boundary(PendingOperation&);
 bool probe_wire_valid(const WireCommand&) const;
 probe::Session& edit_probe();
 std::optional<std::string> reported_firmware_version_;
 MachineConfig config_;bool disposed_=false,dirty_=false,dispatching_=false,snapshot_emitted_=false;bool initial_greeting_=false,greeting_ack_pending_=false;std::uint64_t now_=0,transition_started_=0,last_receive_at_=0;
 ConnectionState connection_;CommandArbiter arbiter_;TelemetryStore telemetry_;LineDecoder decoder_;PollingScheduler polling_;
 std::deque<RequestKey> terminal_;std::optional<MachineRequest> opening_,closing_;std::vector<MachineEffect> effects_;
 Result<std::vector<MachineEffect>> dispatch_impl(const MachineEvent&);
 bool terminal(const RequestKey&) const;
 std::optional<RequestKey> allocate_wire_key();
 void complete(const MachineRequest&,Result<JsonValue>,DeliveryState,std::optional<std::string> meaning={});
 void request(const MachineRequest&);void cancel(const RequestKey&);void receipt(const TransportWriteCompleted&);
 PendingOperation operation(std::optional<MachineRequest>,std::vector<WireCommand>);
 void pump();void receive(const Bytes&);void drain();void tick();
 bool current_data_key(const RequestKey&) const;
 JsonValue refresh_result(const PendingOperation&) const;
 void finish_operation(Result<JsonValue>,DeliveryState,std::optional<std::string> meaning={});
 void terminate_all(const ScError&);void fault(const ScError&);std::vector<std::string> query_kinds() const;
public:
 explicit PortableMachineService(const MachineConfig&,const probe::Qualification* = nullptr);
 Result<std::vector<MachineEffect>> dispatch(const MachineEvent&) override;
 void dispose() override;
};
}
