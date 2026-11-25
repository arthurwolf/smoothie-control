#include "internal/service.hpp"
#include <limits>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::machine_detail;
namespace {
void check(bool condition){if(!condition)throw std::runtime_error("machine telemetry parity regression");}
}
void telemetry_parity_tests(){
 MachineConfig config;config.profile.id="telemetry-parity";config.profile.axis_map={{"x","X"}};config.profile.units={{"x","mm"}};config.telemetry_policy.stale_after_ms=100;
 TelemetryStore store(config);
 JsonValue::Object observation{{"probe","triggered"},{"door","closed"},{"sd_present",true},{"coolant","on"},{"light","off"},{"spindle_rpm",1000},{"laser_power",25},{"tool",2},{"work_offset",3},{"layer",5},{"layer_count",10},{"elapsed_s",12},{"remaining_s",30},{"overrides",JsonValue::Object{{"feed",120},{"speed",90},{"flow",105}}},{"power",JsonValue::Object{{"state","on"},{"voltage",24},{"current",2}}},{"network",JsonValue::Object{{"connected",true},{"ssid","workshop"},{"ip","192.168.1.2"},{"rssi",-50}}},{"fans",JsonValue::Array{JsonValue::Object{{"id","part.cooling"},{"percent",50},{"rpm",1200}}}}};
 check(store.host_observation(observation,10).ok);auto snapshot=store.export_snapshot();check(snapshot.targets.empty()&&snapshot.spindle&&snapshot.laser&&snapshot.tool&&snapshot.work_offset&&snapshot.power&&snapshot.network&&snapshot.fans&&snapshot.fans->size()==1);check(snapshot.network->ssid=="workshop"&&snapshot.overrides->feed->value==120&&snapshot.job.layer->value==5);check(snapshot.sd_present&&snapshot.sd_present->has_value()&&**snapshot.sd_present);
 store.stale(11,true);snapshot=store.export_snapshot();check(snapshot.network->ssid=="workshop"&&snapshot.spindle->speed->validity==Validity::known);
 const auto previous=store.extras;const auto previous_labels=store.labels.size();const auto previous_time=store.snapshot.timestamp;
 check(!store.host_observation(JsonValue::Object{{"power",JsonValue::Object{{"state","off"}}},{"fans",JsonValue::Array{JsonValue::Object{{"id","bad"},{"percent",101}}}}},12).ok);check(store.extras.size()==previous.size()&&store.labels.size()==previous_labels&&store.snapshot.timestamp==previous_time&&store.export_snapshot().power->state=="on");
 for(const auto& bad:std::vector<JsonValue>{nullptr,JsonValue::Array{},JsonValue::Object{{"unknown",1}},JsonValue::Object{{"tool",0.5}},JsonValue::Object{{"elapsed_s",std::numeric_limits<double>::infinity()}},JsonValue::Object{{"network",JsonValue::Object{{"connected",true},{"ssid",""}}}},JsonValue::Object{{"fans",JsonValue::Array{JsonValue::Object{{"id","same"},{"percent",10}},JsonValue::Object{{"id","same"},{"percent",20}}}}}})check(!store.host_observation(bad,12).ok);
 check(store.host_observation(JsonValue::Object{{"network",JsonValue::Object{{"connected",false}}},{"power",JsonValue::Object{{"state","off"}}},{"fans",JsonValue::Array{}}},20).ok);snapshot=store.export_snapshot();check(!snapshot.network->ssid&&!snapshot.network->rssi&&!snapshot.power->voltage&&!snapshot.fans);
 store.stale(110);snapshot=store.export_snapshot();check(snapshot.probe=="unknown"&&snapshot.spindle->speed->validity==Validity::stale&&snapshot.sd_present&&!snapshot.sd_present->has_value());check(snapshot.power->state=="off");store.stale(120);check(store.export_snapshot().power->state=="unknown");
 check(store.observe("<Idle|F:100,120|S:1500>","status",130));snapshot=store.export_snapshot();check(snapshot.overrides->feed->value==120&&snapshot.spindle->speed->value==1500);store.stale(131,true);snapshot=store.export_snapshot();check(snapshot.overrides->feed->validity==Validity::stale);
 check(store.observe("<Idle|L:50|S:1500>","status",140));snapshot=store.export_snapshot();check(snapshot.laser->power->value==50&&!snapshot.spindle);
 check(store.observe("SD printing byte 25/100","job_progress",150));snapshot=store.export_snapshot();check(snapshot.job.total->value==100&&snapshot.job.percent->value==25);check(!store.observe("SD printing byte 1/9007199254740992","job_progress",150));
 check(store.observe("file: part.gcode, 50 % complete, elapsed time: 01:02:03, est time: 00:10:00","job_time",160));snapshot=store.export_snapshot();check(snapshot.job.elapsed_s->value==3723&&snapshot.job.remaining_s->value==600);check(!store.observe("file: part, 101 % complete, elapsed time: 01:00:00","job_time",161));check(!store.observe("file: part, 10 % complete, elapsed time: 01:60:00","job_time",161));
 check(store.observe("Not currently playing","job_time",170));check(!store.export_snapshot().job.elapsed_s);check(store.observe("T:20 /200","temperature",180));check(store.export_snapshot().targets.at("T").value==200);
 check(store.host_observation(JsonValue::Object{{"fans",JsonValue::Array{JsonValue::Object{{"id","zeta"},{"percent",10}},JsonValue::Object{{"id","alpha"},{"percent",20}}}}},190).ok);
 snapshot=store.export_snapshot();check(snapshot.fans&&snapshot.fans->size()==2&&snapshot.fans->at(0).id=="zeta"&&snapshot.fans->at(1).id=="alpha");
 check(!store.host_observation(JsonValue::Object{{"fans",JsonValue::Array{JsonValue::Object{{"id","bad"},{"percent",101}}}}},191).ok);check(store.export_snapshot().fans->at(0).id=="zeta");
 check(store.host_observation(JsonValue::Object{{"fans",JsonValue::Array{JsonValue::Object{{"id","alpha"},{"percent",30}}}}},192).ok);check(store.export_snapshot().fans->size()==1&&store.export_snapshot().fans->at(0).id=="alpha");
 store.snapshot.job.state="selected";store.snapshot.job.path="/sd/part.gcode";
 check(store.observe("Not SD printing","job_progress",200));
 check(std::holds_alternative<std::nullptr_t>(std::get<JsonValue::Object>(store.query_result("job_progress").data).at("idle_observed_at").data));
 check(store.observe("SD printing byte 0/100","job_progress",200));
 check(store.observe("file: part.gcode,   5.0 % complete, elapsed time: 00:00:13","job_time",200));
 check(store.export_snapshot().job.elapsed_s->value==13);
 check(store.observe("SD print is paused at 0/100","job_time",201));
 check(!store.export_snapshot().job.elapsed_s);
 check(store.export_snapshot().job.state=="selected"&&store.export_snapshot().job.path=="/sd/part.gcode");
 check(store.observe("File selected","status",201));
 check(store.export_snapshot().job.state=="unknown"&&!store.export_snapshot().job.path);
 check(store.observe("SD printing byte 25/100","job_progress",202));
 check(store.observe("Not SD printing","job_progress",203));
 check(std::get<double>(std::get<JsonValue::Object>(store.query_result("job_progress").data).at("idle_observed_at").data)==203);
 store.stale(303);
 check(std::holds_alternative<std::nullptr_t>(std::get<JsonValue::Object>(store.query_result("job_progress").data).at("idle_observed_at").data));
 check(store.export_snapshot().job.state=="unknown"&&!store.export_snapshot().job.progress&&!store.export_snapshot().job.total);
 check(store.observe("Done printing file","status",304));
 check(std::holds_alternative<std::nullptr_t>(std::get<JsonValue::Object>(store.query_result("job_progress").data).at("idle_observed_at").data));
 check(store.observe("Not currently playing","job_progress",305));
 check(std::get<double>(std::get<JsonValue::Object>(store.query_result("job_progress").data).at("idle_observed_at").data)==305);
 check(store.export_snapshot().job.state=="complete");
 store.release_observations();check(store.extras.empty()&&store.labels.empty()&&store.host_keys.empty()&&store.fan_order.empty());
}
