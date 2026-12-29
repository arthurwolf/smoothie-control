#pragma once
// Isolated controller transcript. The harness has no transport implementation.
void probe_channel_test(){
 MachineSnapshot idle;
 idle.machine_state="Idle";idle.job.state="idle";idle.configured_axes.emplace();
 for(const char* axis:{"X","Y","Z"}){
  idle.configured_axes->emplace(axis,axis);
  idle.homed[axis]="known_homed";
 }
 check(probe_motion_ready(idle),"Idle homed pickup refused");
 auto changed=idle;changed.door="open";
 check(!probe_motion_ready(changed),"Open door allowed pickup");
 changed=idle;changed.job.state="paused";
 check(!probe_motion_ready(changed),"Paused job allowed pickup");
 changed=idle;changed.job.reported_name="job.nc";
 check(!probe_motion_ready(changed),"New playback allowed pickup");
 changed=idle;changed.homed.erase("Z");
 check(!probe_motion_ready(changed),"Lost Z reference allowed pickup");
 changed=idle;changed.configured_axes->erase("X");
 check(!probe_motion_ready(changed),"Missing X mapping allowed pickup");
 using K=MachineIntent::Kind;
 struct Port final:probe::Qualification {
  bool feedback=true,changed_surface=false,revoked=false;
  bool future=false,wrong_session=false,expired=false,missing_stamp=false;
  bool travel_boundary=false,feed_boundary=false;
  bool spot=false;
  bool supports(const MachineSnapshot&,probe::Routine r) const override{
   return r==(spot?probe::Routine::z_surface:probe::Routine::z_plate);
  }
  bool approves(const probe::Identity&,probe::Point from,const probe::Command& leg) const override{
   return (spot||(from[0]==0&&leg.target[0]==0))&&from[1]==0&&leg.target[1]==0;
  }
  std::optional<probe::Context> observe(const MachineSnapshot&,probe::Routine,std::uint64_t now) const override{
   if(!feedback)return {};
   probe::Context c;
   if(spot)c.ball=1;
   c.minimum={-30,-30,-30};c.maximum={30,30,30};c.margin=.5;c.feed_limit=180;c.deadline=3000;c.qualified_clear=true;
   if(changed_surface)c.surface_z+=.2;
   if(revoked)c.qualified_clear=false;
   if(travel_boundary)c.minimum[2]=-10.9999997;
   if(feed_boundary)c.feed_limit=59.9999997;
   auto& o=c.observed;
   o.work.owner={1,1,1,4,1,0,"regression-profile"};
   if(!missing_stamp)c.feedback_at=expired?now-1001:now+(future?1:0);
   if(wrong_session)++o.work.owner.session;
   o.homed=o.selected_input=o.spindle_off=o.laser_off=o.tool_seated=o.interlocked=true;
   return c;
  }
 } port;
 enum class Scenario {success,duplicate_pose,duplicate_home,wrong_input,duplicate_input,host_before_ack,host_after_ack,missing_pose,spot_guarded,spot_plain,miss,paused,mixed,duplicate_idle,lost_after_lift,future_after_lift,changed_session_after_lift,
                      stale_after_lift,unstamped_after_lift,changed_surface,revoked_clearance,rounded_target,rounded_feed};
 for(auto scenario:{Scenario::duplicate_pose,Scenario::duplicate_home,Scenario::wrong_input,Scenario::duplicate_input,
                    Scenario::host_before_ack,Scenario::host_after_ack,
                    Scenario::missing_pose,Scenario::success,Scenario::spot_guarded,Scenario::spot_plain,Scenario::miss,Scenario::paused,Scenario::mixed,Scenario::duplicate_idle,Scenario::lost_after_lift,
                    Scenario::future_after_lift,Scenario::changed_session_after_lift,
                    Scenario::stale_after_lift,Scenario::unstamped_after_lift,
                    Scenario::changed_surface,Scenario::revoked_clearance,Scenario::rounded_target,Scenario::rounded_feed}){
  const bool miss=scenario==Scenario::miss;
  const bool mixed_source=scenario==Scenario::host_before_ack||scenario==Scenario::host_after_ack;
  port=Port{};
  port.spot=scenario==Scenario::spot_guarded||scenario==Scenario::spot_plain;
  port.travel_boundary=scenario==Scenario::rounded_target;
  port.feed_boundary=scenario==Scenario::rounded_feed;
  Harness h;
  auto cfg=config(h.authority);
  cfg.telemetry_policy.poll_interval_ms=10;
  auto& p=cfg.profile;
  p.axis_map={{"x","X"},{"y","Y"},{"z","Z"}};p.units={{"x","mm"},{"y","mm"},{"z","mm"}};
  for(auto id:{"x","y","z"})p.axis_limits[id]={-30,30,180};
  p.firmware_version="test-v2";
  for(auto key:{"query.machine_config","query.firmware_identity","query.work_systems","probe_search","probe_search.Z","probe_sample.Z","probe_write","probe_cycle"})p.capabilities[key]=true;
  auto service=create_machine_service(cfg,&port);
  check(service.ok,"Probe service creation");
  h.service=std::move(service.value);
  const auto channel=h.open();
  auto id=h.data(channel,"[zprobe]\nenable=true\nprobe_pin=PB10\n\x1a",2);
  check(writes(id)==std::vector<std::string>{"M115\n"},"Firmware identity request");
  h.data(channel,"FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:test-v2, PROTOCOL_VERSION:1.0\nok\n",4);
  std::uint64_t now=scenario==Scenario::stale_after_lift?1021:21;
  if(!miss)check(writes(h.dispatch(Tick{},now-1))==std::vector<std::string>{"$G\n"},"Background units missing");
  std::string z="10",offset="0";
  bool closed=false;
  unsigned written=0;
  bool observed_unknown=false;
  for(std::string action:{"review","start","apply"}){
   auto req=request(unsigned(now),intent(K::probe_cycle));
   req.origin.service=Origin::Service::core;req.origin.node_id="probe_"+action;req.origin.screen_instance_id=1;
   req.intent.target=action;
   auto& input=req.intent.selection.emplace();
   input.routine="z_plate";input.session=1;input.run=action=="review"?0:1;input.options["progressive"]=false;
   if(port.spot){
    input.routine="z_surface";input.values["x_spot"]=5;input.values["safe_z"]=10;
    input.options["protected"]=scenario==Scenario::spot_guarded;
   }
   if(port.travel_boundary)input.values["travel"]=14.9999996;
   if(port.feed_boundary)input.values["feed"]=59.9999996;
   port.revoked=scenario==Scenario::revoked_clearance&&action=="start";
   port.changed_surface=scenario==Scenario::changed_surface&&action=="apply";
   auto effects=h.dispatch(MachineRequestEvent{req},now++);
   if(!miss&&action=="review"){
    check(writes(effects).empty()&&completions(effects).empty(),"Review must wait for the background status");
    effects=h.data(channel,"[GC:G0 G54 G17 G21 G90 G94 M0 M5 M9 T0 F60 S0]\nok\n",now++);
    check(writes(effects)==std::vector<std::string>{"get status\n"},"Review interrupted the status read");
    effects=h.data(channel,"Idle|MPos:0,0,10|WPos:0,0,10\nok\n",now++);
    check(writes(effects)==std::vector<std::string>{"$G\n"},"Review needs independent preflight after polling");
   }
   if(action=="review"){
    const auto concurrent=h.send(500,intent(K::query,"machine_config"),now++);
    const auto rejected=completions(concurrent);
    check(writes(concurrent).empty()&&rejected.size()==1&&!rejected.front().result.ok&&
          rejected.front().result.error.code=="busy","Review allowed configuration replacement");
   }
   for(unsigned step=0;step<80&&completions(effects).empty();step++){
    for(const auto& effect:effects)if(auto update=std::get_if<SnapshotChanged>(&effect)){
     const auto& state=update->snapshot;
     if(state.probing&&state.probing->stage=="Search"&&!state.status_observed_at&&!state.probe){
      observed_unknown=true;
      check(state.probing->position.empty()&&state.probing->review.find("Probe input unknown")!=std::string::npos,
            "Search reused pre-motion input or pose");
     }
    }
    auto lines=writes(effects);
    check(lines.size()==1,"Probe must submit one command");
    const auto& line=lines[0];
    std::string reply;
    if(line=="$G\n")reply="[GC:G0 G54 G17 G21 G90 G94 M0 M5 M9 T0 F60 S0]\n";
    else if(line=="$# V\n"){
     reply="[current WCS: G54]\n[G54:0,0,"+offset+"]\n";
     for(const std::string name:{"G55","G56","G57","G58","G59","G59.1","G59.2","G59.3","G28","G30","G92","Tool Offset"})
      reply+="["+name+":0,0,0]\n";
     reply+="[PRB:1,2,3:1]\n";
    }else if(line=="G28.6\n")reply="X:1 Y:1 Z:1\n";
    else if(line=="M27\n"){
     if(action=="start"&&(scenario==Scenario::paused||scenario==Scenario::mixed||scenario==Scenario::duplicate_idle)){
      const bool duplicate=scenario==Scenario::duplicate_idle;
      auto pending=h.data(channel,duplicate?"Not currently playing\n":"SD printing byte 10/100\n",now++);
      check(completions(pending).empty()&&writes(pending).empty(),"Released channel before playback acknowledgement");
      if(scenario!=Scenario::paused)reply="Not currently playing\n";
     }else reply="Not currently playing\n";
    }
    else if(line=="M119\n"){
     if(scenario==Scenario::success)now+=5;
     reply=closed?"(Probe)PB10:1\n":"(Probe)PB10:0\n";
    }
    else if(line=="get status\n")reply="<Idle|MPos:0,0,"+z+"|WPos:0,0,"+z+">\n";
    else if(line=="G38.3 Z-6 F60\n"){
     check(action=="start"&&z=="10","Invalid guarded approach");
     reply="[PRB:0,0,4:0]\n";z="4";
    }else if(line=="G38.2 Z-15 F60\n"){
     check(action=="start"&&z=="4","Wrong start point");
     if(miss)reply="[PRB:0,0,-11:0]\nALARM: Probe fail\n";
     else{reply="[PRB:0,0,0:1]\n";z="0";closed=true;}
    }else if(line=="G53 G1 Z4 F60\n"||line=="G53 G1 Z2 F60\n"||line=="G53 G1 Z10 F60\n"){
     check(action=="start","Movement outside cycle");
     z=line.substr(8,line.find(" F")-8);closed=false;
     if(scenario==Scenario::lost_after_lift&&z=="10")port.feedback=false;
     if(scenario==Scenario::future_after_lift&&z=="10")port.future=true;
     if(scenario==Scenario::changed_session_after_lift&&z=="10")port.wrong_session=true;
     if(scenario==Scenario::stale_after_lift&&z=="10")port.expired=true;
     if(scenario==Scenario::unstamped_after_lift&&z=="10")port.missing_stamp=true;
    }else if(line=="G10 L2 P1 Z-3\n"){
     check(action=="apply"&&z=="10"&&!closed,"Premature write");
     ++written;offset="-3";
    }else check(line=="M400\n","Unexpected probe command");
    if(action=="start"){
     if(line=="get status\n"&&scenario==Scenario::duplicate_pose)reply="<Run|MPos:0,0,9|WPos:0,0,9>\n"+reply;
     if(line=="get status\n"&&scenario==Scenario::missing_pose)reply.clear();
     if(line=="G28.6\n"&&scenario==Scenario::duplicate_home)reply="X:1 Y:1 Z:0\n"+reply;
     if(line=="M119\n"&&scenario==Scenario::wrong_input)reply="(Probe)PB11:0\n";
     if(line=="M119\n"&&scenario==Scenario::duplicate_input)reply="(Probe)PB10:1\n"+reply;
     if(line=="M119\n"&&mixed_source){
      const bool early=scenario==Scenario::host_before_ack;
      auto interim=h.data(channel,early?"(Probe)PB10:1\n":"(Probe)PB10:1\nok\n",now++);
      check(completions(interim).empty(),"Probe completed before status");
      if(early)check(writes(interim).empty(),"Released probe channel before acknowledgement");
      else check(writes(interim)==std::vector<std::string>{"get status\n"},"Missing status check after probe");
      auto host=h.dispatch(HostObservation{JsonValue::Object{{"probe","open"}}},now++);
      check(completions(host).empty()&&writes(host).empty(),"Host observation advanced the probe channel");
      bool visible=false;
      for(const auto& effect:host)if(auto update=std::get_if<SnapshotChanged>(&effect))
       visible=update->snapshot.probe=="open";
      check(visible,"Host probe observation was not delivered");
      if(!early){effects=std::move(interim);continue;}
      reply.clear();
     }
    }
    effects=h.data(channel,reply+"ok\n",now++);
   }
   auto done=completions(effects);
   check(done.size()==1,"Missing cycle completion");
   if(action=="start"&&(scenario==Scenario::duplicate_pose||scenario==Scenario::missing_pose||
      scenario==Scenario::duplicate_home||scenario==Scenario::wrong_input||scenario==Scenario::duplicate_input||mixed_source)){
    check(!done.front().result.ok&&written==0&&offset=="0"&&z=="10","Conflicting input allowed motion");
    break;
   }
   if(port.spot){
    check(action=="review"&&done.front().result.ok==(scenario==Scenario::spot_plain)&&written==0&&z=="10",
          "Review failed to distinguish protected XY travel on a Z-only controller");
    break;
   }
   if(action=="start"&&(scenario==Scenario::paused||scenario==Scenario::mixed||scenario==Scenario::duplicate_idle)){
    check(!done.front().result.ok&&z=="10"&&written==0&&offset=="0","Ambiguous playback allowed probe movement");
    break;
   }
   if(port.revoked||port.changed_surface){
    check(!done.front().result.ok&&written==0&&offset=="0"&&z=="10"&&
          done.front().result.error.message.find("Probe setup changed")==0,"Stale fixture passed review");
    break;
   }
   if(port.travel_boundary||port.feed_boundary){
    check(!done.front().result.ok&&written==0&&offset=="0","Rounded command escaped bounds");
    check(action=="review"&&z=="10","Rounded limit was not rejected before motion");
    break;
   }
   if(scenario!=Scenario::success&&scenario!=Scenario::changed_surface&&!miss&&action=="start"){
    check((!port.feedback||port.future||port.wrong_session||port.expired||port.missing_stamp)&&
          !done.front().result.ok&&written==0&&offset=="0","Feedback loss changed offset");
    check(done.front().result.error.message.find("No matching machine feedback")==0,"Missing feedback diagnosis");
    bool stopped=false;
    for(const auto& effect:effects)if(auto p=std::get_if<SnapshotChanged>(&effect)){
     const auto& s=p->snapshot;
     stopped=s.probing&&s.probing->stage=="Stopped"&&!s.probing->verified&&
      s.probing->review.find("No matching machine feedback")==0&&!s.capabilities.at("probe_apply");
    }
    check(stopped,"Feedback loss did not persist on the stopped screen");break;
   }
   if(miss&&action=="start"){
    check(!done.front().result.ok&&offset=="0"&&written==0,"Miss changed offset");break;
   }
   if(!done.front().result.ok)std::cerr<<action<<": "<<done.front().result.error.message<<" at "<<now<<"\n";
   check(done.front().result.ok,"Cycle request failed");
  }
  if(scenario==Scenario::success)check(observed_unknown,"Did not invalidate pre-motion switch report");
  check(written==(scenario==Scenario::success?1u:0u),"Incorrect work writes");
 }
}
