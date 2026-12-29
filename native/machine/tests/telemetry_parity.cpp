#include "internal/service.hpp"
#include <limits>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::machine_detail;
namespace {
void check_at(bool condition,int line){if(!condition)throw std::runtime_error("machine telemetry parity regression at line "+std::to_string(line));}
#define check(condition) check_at((condition),__LINE__)
void check_status_work_axes(MachineProfile::Generation generation){
 MachineConfig config;
 config.profile.firmware_generation=generation;
 config.profile.axis_map={{"x","X"},{"y","Y"}};
 config.profile.units={{"x","mm"},{"y","mm"}};
 config.profile.axis_limits["x"].min=-20;
 config.profile.axis_limits["x"].max=150;
 config.profile.axis_limits["y"].max=90;
 config.telemetry_policy.stale_after_ms=100;
 TelemetryStore store(config);
 const auto work=[&]{return store.export_snapshot().status_work_axes;};
 check(store.observe("[GC:G21]","modal_state",1));
 check(store.observe("<Run|WPos:10,20,0>","status",2));
 check(work().at("x").value==10&&work().at("y").observed_at==2);
 check(work().at("y").validity==Validity::unknown);
 check(store.observe("[GC:G55 G21]","modal_state",2));
 check(store.export_snapshot().work_offset->value==2);
 check(store.origin_context()&&store.origin_context()->first=="mm"&&store.origin_context()->second==2);
 store.extras.at("work_offset").unit="wcs";
 check(store.origin_context().has_value());
 store.extras.at("work_offset").unit="mm";
 check(!store.origin_context());
 store.extras.at("work_offset").unit="index";
 check(store.observe("<Idle|WPos:10,20,0|MPos:30,40,0>","status",2));
 check(store.export_snapshot().status_machine_axes.at("x").value==30);
 check(store.observe("<Idle|WPos:10,20,0>","status",2));
 check(store.export_snapshot().status_machine_axes.empty());
 check(store.export_snapshot().machine_axes.at("x").value==30);
 check(store.observe("[GC:G54 G55 G21]","modal_state",2));
 check(!store.export_snapshot().work_offset);
 check(store.observe("X:99 Y:98","position",3));
 check(store.export_snapshot().axes.at("x").value==99&&work().at("x").value==10);
 check(store.export_snapshot().timestamp==3&&store.export_snapshot().status_observed_at==2);
 check(store.observe("<Run|WPos:11>","status",4));
 check(work().count("x")==1&&work().count("y")==0);
 check(store.observe("<Run|WPos:11,20|WPos:12,21>","status",5));
 check(work().empty());
 check(store.observe("<Idle|WPos:15,25,0>","status",6));
 check(work().at("y").value==25&&work().at("y").validity==Validity::known);
 check(store.stale(7,true)&&work().empty());
 check(!store.export_snapshot().status_observed_at);
 check(store.observe("[GC:G21]","modal_state",8));
 check(store.observe("<Idle|WPos:15,25,0>","status",9));
 store.invalidate_motion();
 check(work().empty()&&!store.export_snapshot().status_observed_at);
 check(store.observe("ALARM:fixture","status",10)&&work().empty());
 check(store.observe("<Run|WPos:18,28,0>","status",11));
 check(work().at("x").validity==Validity::unknown);
 check(store.stale(111)&&work().empty());
 const auto bounds=store.export_snapshot().configured_axis_limits;
 check(bounds.at("x").min==-20&&bounds.at("x").max==150&&!bounds.at("y").min&&bounds.at("y").max==90);
}
}
void telemetry_parity_tests(){
 check_status_work_axes(MachineProfile::Generation::v1);
 check_status_work_axes(MachineProfile::Generation::v2);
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
 check(snapshot.overrides&&!snapshot.overrides->feed);
 check(snapshot.overrides->speed->validity==Validity::stale&&snapshot.overrides->flow->validity==Validity::stale);
 check(store.observe("<Run|F:x,100|L:40|L:41|S:0.5>","status",141));
 snapshot=store.export_snapshot();check(!snapshot.laser&&!snapshot.spindle&&snapshot.overrides&&!snapshot.overrides->feed);
 store.snapshot.interface_profile.laser=true;
 check(store.observe("<Run|F:20,30,90|S:0.5>","status",142));
 snapshot=store.export_snapshot();check(!snapshot.spindle&&snapshot.overrides->feed->value==90);
 check(store.observe("<Run|L:0|S:0.5>","status",143));
 snapshot=store.export_snapshot();check(snapshot.laser->power->value==0&&!snapshot.spindle);
 check(store.observe("<Idle|WPos:0,0,0>","status",144));
 check(!store.export_snapshot().laser);
 store.snapshot.interface_profile.laser=false;
 check(store.host_observation(JsonValue::Object{{"spindle_rpm",900}},145).ok);
 check(store.observe("<Idle|WPos:0,0,0>","status",146));
 check(store.export_snapshot().spindle->speed->value==900);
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

 MachineConfig v2_config=config;
 v2_config.profile.firmware_generation=MachineProfile::Generation::v2;
 for(const auto* query:{"job_progress","job_time"}){
  TelemetryStore idle(v2_config);
  idle.snapshot.job.state="selected";
  idle.snapshot.job.path="/sd/next.gcode";
  check(idle.observe("Not currently playing",query,306));
  const auto disputed=idle.export_snapshot();
  check(disputed.job.state=="unknown"&&!disputed.job.path&&disputed.capabilities.at("job.playback_disputed"));
  check(std::holds_alternative<std::nullptr_t>(std::get<JsonValue::Object>(idle.query_result("job_progress").data).at("idle_observed_at").data));
 }
 TelemetryStore selected(v2_config);
 selected.snapshot.job.state="selected";
 selected.snapshot.job.path="/sd/next.gcode";
 for(const auto* line:{"Done printing file","Done printing file."}){
  check(selected.observe(line,"status",306));
  const auto disputed=selected.export_snapshot();
  check(disputed.job.state=="unknown"&&!disputed.job.path&&disputed.capabilities.at("job.playback_disputed"));
 }
 check(selected.observe("Not SD printing","job_progress",307));
 check(!selected.export_snapshot().capabilities.count("job.playback_disputed"));
 TelemetryStore v2(v2_config);
 // Captured on the V2 firmware: a paused open file answers M27 with bytes.
 check(v2.observe("SD printing byte 1316/2000000","job_progress",310));
 if(v2.export_snapshot().job.state=="running")
  throw std::runtime_error("Smoothieware V2 byte count misclassified a paused file as running");
 check(v2.observe("SD print is paused at 1316/2000000","job_time",311));
 check(v2.export_snapshot().job.state=="paused");
 check(v2.observe("file: /sd/reviewed.gcode,   0.0 % complete, elapsed time: 00:00:00","job_time",312));
 check(v2.export_snapshot().job.state=="running");

 MachineConfig v1_config=config;
 v1_config.profile.firmware_generation=MachineProfile::Generation::v1;
 v1_config.profile.capabilities["query.job_time"]=true;
 TelemetryStore v1(v1_config);
 check(v1.observe("SD printing byte 25/100","job_progress",320));
 check(v1.export_snapshot().job.state=="unknown");
 check(v1.observe("SD print is paused at 25/100","job_time",321));
 check(v1.export_snapshot().job.state=="paused"&&!v1.export_snapshot().job.path);
 check(v1.observe("SD printing byte 25/100","job_progress",322));
 check(v1.export_snapshot().job.state=="paused");
 check(v1.observe("file: /sd/part.gcode, 25 % complete, elapsed time: 00:01:02","job_time",323));
 check(v1.export_snapshot().job.state=="running");
}
#undef check
