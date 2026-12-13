#include "internal/service.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::machine_detail;
namespace {
void require(bool value){if(!value)throw std::runtime_error("new machine intent parity regression");}
struct Authority final:AuthorizationPort{Result<AuthorizationDecision> authorize(const HostGrantRef&,const Origin&,const MachineIntent&,std::uint64_t)override{return Result<AuthorizationDecision>::success({true,{},{}});}};
}
void intent_parity_tests(){
 Authority authority;MachineConfig c;c.authorization_port=&authority;c.profile.id="intent-parity";c.profile.firmware_generation=MachineProfile::Generation::v2;c.profile.axis_map={{"x","X"},{"z","Z"},{"a","A"}};c.profile.units={{"x","mm"},{"z","mm"},{"a","degree"}};
 for(const auto* cap:{"override","override.feed","babystep","z_offset","tool","work_offset","query.machine_config","query.job_time"})c.profile.capabilities[cap]=true;
 MachineSnapshot s;s.machine_state="Idle";s.timestamp=1;s.job.state="idle";MachineIntent i;
 auto wire=[&](const char* expected){auto result=serialize(c,i,s);require(result.ok&&result.value.size()==1&&result.value[0].text==expected);};
 auto fails=[&](const char* code){auto result=serialize(c,i,s);require(!result.ok&&result.error.code==code);};
 c.profile.capabilities["job.start"]=true;
 s.job.state="selected";s.job.path="/sd/selected.nc";i.kind=MachineIntent::Kind::job_start;
 i.path="/sd/reviewed.nc";fails("selection_changed");
 i.path="/sd/selected.nc";wire("M24\n");
 i={};s.job.state="idle";s.job.path.reset();
 i.kind=MachineIntent::Kind::set_override;i.target="feed";i.percent=100.5;wire("M220 S101\n");i.percent=9;fails("out_of_range");i.percent=std::numeric_limits<double>::quiet_NaN();fails("out_of_range");i.percent=500;c.profile.override_limits["feed"]={1,1000};wire("M220 S500\n");require(validate_config(c).ok);c.profile.override_limits["feed"]={0,1000};require(!validate_config(c).ok);c.profile.override_limits.clear();i.target="speed";i.percent=100;fails("missing_capability");c.profile.capabilities["override.speed"]=true;wire("M221 S100\n");c.profile.capabilities["override.flow"]=true;fails("invalid_profile");c.profile.capabilities["override.flow"]=false;
 i={};i.kind=MachineIntent::Kind::set_babystep;i.axis="z";i.delta=-0.01;wire("G43.2 Z-0.01\n");i.delta=0;fails("out_of_range");i.delta=0.000000001;fails("out_of_range");i.delta=0.1;i.axis="a";fails("invalid_axis");i.axis="z";s.timestamp=0;fails("busy");s.timestamp=1;s.job.state="running";fails("busy");c.profile.capabilities["babystep.during_job"]=true;fails("busy");s.machine_state="Run";wire("G43.2 Z0.1\n");s.machine_state="Hold:0";wire("G43.2 Z0.1\n");s.machine_state="Alarm";fails("busy");s.machine_state="unknown";fails("busy");s.job.state="paused";s.machine_state="Idle";wire("G43.2 Z0.1\n");s.job.state="idle";
 i={};i.kind=MachineIntent::Kind::set_z_offset;i.value=-2.5;wire("M206 Z-2.5\n");i.value=51;fails("out_of_range");
 i={};i.kind=MachineIntent::Kind::set_tool;i.tool=255;wire("T255\n");i.tool=0.5;fails("out_of_range");i.tool=0;s.machine_state="unknown";fails("busy");s.machine_state="Idle";
 i={};i.kind=MachineIntent::Kind::set_work_offset;i.index=7;wire("G59.1\n");i.index=9;wire("G59.3\n");i.zero_axes_present=true;i.zero_axes={"x"};wire("G10 L20 P9 X0\n");i.index=10;fails("out_of_range");
 i={};i.kind=MachineIntent::Kind::set_work_offset;i.index=6;wire("G59\n");i.zero_axes_present=true;fails("invalid_axis");i.zero_axes={"x","z"};wire("G10 L20 P6 X0 Z0\n");i.zero_axes={"x","x"};fails("invalid_axis");i.zero_axes={"a"};fails("invalid_axis");i.index=1.5;fails("out_of_range");
 i={};i.kind=MachineIntent::Kind::query;i.query_kind="machine_config";wire("cat /sd/config.ini -d\n");c.profile.firmware_generation=MachineProfile::Generation::v1;wire("cat /sd/config -d 0\n");i.query_kind="job_time";wire("progress\n");
 auto caps=effective_capabilities(c.profile);require(caps["override.feed"]&&caps["z_offset"]&&caps["babystep.during_job"]);c.profile.capabilities["override"]=false;require(!effective_capabilities(c.profile)["override.feed"]);
 ResponseAssembler response("set_tool");auto reply=response.accept("ok",MachineProfile::Generation::v2,false);require(reply.result&&reply.result->ok);
 ResponseAssembler query("job_time");auto malformed=query.accept("ok",MachineProfile::Generation::v2,false);require(malformed.result&&!malformed.result->ok&&malformed.result->error.code=="malformed_response");
}
