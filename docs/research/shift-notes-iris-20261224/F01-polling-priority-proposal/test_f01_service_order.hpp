#pragma once
// Include after the existing Harness and helper declarations in the isolated
// machine_tests.cpp only. All wire effects are strings; no transport is opened.
void f01_playback_automatic_polling_priority_tests(){
 using K=MachineIntent::Kind;
 Harness h(MachineProfile::Generation::v2,true);
 auto cfg=config(h.authority);
 cfg.profile.capabilities["query.job_time"]=true;
 cfg.telemetry_policy.poll_interval_ms=100;
 cfg.telemetry_policy.stale_after_ms=3000;
 cfg.limits.read_timeout_ms=5000;cfg.limits.write_timeout_ms=5000;
 auto service=create_machine_service(cfg);check(service.ok,"F01 service factory");h.service=std::move(service.value);
 const auto channel=h.open();
 auto select=intent(K::job_select);select.path="/sd/fixture.nc";
 auto selected=request(1,select);selected.expected_opened_bytes=100;
 check(writes(h.dispatch(MachineRequestEvent{selected},2))==std::vector<std::string>{"M23 fixture.nc\n"},"F01 synthetic selection");
 h.data(channel,"File opened:fixture.nc Size:100\nFile selected\nok\n",3);
 auto play=intent(K::job_start);play.path=select.path;
 check(writes(h.send(2,play,4))==std::vector<std::string>{"M24\n"},"F01 single synthetic start effect");
 const auto ack=h.data(channel,"ok\n",5);
 bool starting=false;
 for(const auto& effect:ack)if(auto s=std::get_if<SnapshotChanged>(&effect))starting|=s->snapshot.job.state=="starting";
 // An acknowledgement may produce no changed snapshot if starting was already
 // emitted with the submit event. It must never itself assert Running.
 for(const auto& effect:ack)if(auto s=std::get_if<SnapshotChanged>(&effect))check(s->snapshot.job.state!="running","M24 ACK invented Running");
 const auto slot=[&](std::uint64_t now,const std::string& expected){
  const auto effects=h.dispatch(Tick{},now);check(writes(effects)==std::vector<std::string>{expected},"F01 automatic slot order changed");return effects;
 };
 const auto neither=[&](const std::vector<MachineEffect>& effects){
  for(const auto& effect:effects)if(auto s=std::get_if<SnapshotChanged>(&effect))
   check(s->snapshot.job.state!="running"&&s->snapshot.job.state!="complete","Short EOF fabricated Running or completion");
 };
 slot(101,"progress\n");neither(h.data(channel,"Not currently playing\nok\n",101));
 slot(201,"M27\n");neither(h.data(channel,"Not currently playing\nok\n",201));
 slot(301,"$G\n");
 check(writes(h.data(channel,"[GC:G21]\nok\n",301))==std::vector<std::string>{"get status\n"},"typed status sequence changed");
 neither(h.data(channel,"Run|MPos:1,0,0|WPos:1,0,0\nok\n",301));
 slot(401,"$G\n");
 check(writes(h.data(channel,"[GC:G21]\nok\n",401))==std::vector<std::string>{"M114\n"},"position query lost");
 h.data(channel,"ok\n",401);
 slot(501,"M105\n");h.data(channel,"T:20 /0\nok\n",501);
 slot(601,"M119\n");h.data(channel,"ok\n",601);
 slot(701,"progress\n");neither(h.data(channel,"Not currently playing\nok\n",701));
 slot(801,"M27\n");neither(h.data(channel,"Not currently playing\nok\n",801));
 slot(901,"$G\n");check(writes(h.data(channel,"[GC:G21]\nok\n",901))==std::vector<std::string>{"get status\n"},"idle typed status path lost");
 neither(h.data(channel,"Idle|MPos:1,0,0|WPos:1,0,0\nok\n",901));
 // Positive fresh Idle plus fresh byte-progress idle response, not prior Run,
 // now permits normal background rotation. Explicit query schedule remains.
 slot(1001,"$G\n");check(writes(h.data(channel,"[GC:G21]\nok\n",1001))==std::vector<std::string>{"get status\n"},"normal resumed status");
 h.data(channel,"Idle|MPos:1,0,0|WPos:1,0,0\nok\n",1001);
 slot(1101,"$G\n");check(writes(h.data(channel,"[GC:G21]\nok\n",1101))==std::vector<std::string>{"M114\n"},"normal position");
 h.data(channel,"ok\n",1101);
 slot(1201,"M105\n");h.data(channel,"T:20 /0\nok\n",1201);
 slot(1301,"M119\n");h.data(channel,"ok\n",1301);
 slot(1401,"G28.6\n"); // intercepted only; never drive a real controller
}

// Distinct captured edge: EOF can appear before the first free Tick. The
// existing parser is left alone; the scheduler must remember submission.
void f01_completion_before_first_poll_test(){
 using K=MachineIntent::Kind;
 Harness h(MachineProfile::Generation::v2,true);
 auto cfg=config(h.authority);cfg.profile.capabilities["query.job_time"]=true;
 cfg.telemetry_policy.poll_interval_ms=100;cfg.telemetry_policy.stale_after_ms=3000;
 cfg.limits.read_timeout_ms=5000;cfg.limits.write_timeout_ms=5000;
 auto svc=create_machine_service(cfg);check(svc.ok,"F01 early EOF service");
 h.service=std::move(svc.value);const auto channel=h.open();
 // Advance normal automatic cursor to immediately before homing, with
 // typed mocked responses. Explicitly preserve its prior Idle data.
 auto run=[&](std::uint64_t at,const std::string& cmd){check(writes(h.dispatch(Tick{},at))==std::vector<std::string>{cmd},"early EOF prior cursor");};
 run(101,"$G\n");check(writes(h.data(channel,"[GC:G21]\nok\n",101))==std::vector<std::string>{"get status\n"},"early EOF status");
 h.data(channel,"Idle|MPos:1,0,0|WPos:1,0,0\nok\n",101);
 run(201,"$G\n");check(writes(h.data(channel,"[GC:G21]\nok\n",201))==std::vector<std::string>{"M114\n"},"early EOF position");
 h.data(channel,"ok\n",201);run(301,"M105\n");h.data(channel,"T:20 /0\nok\n",301);
 run(401,"M119\n");h.data(channel,"ok\n",401);
 auto select=intent(K::job_select);select.path="/sd/fixture.nc";auto selected=request(1,select);selected.expected_opened_bytes=100;
 check(writes(h.dispatch(MachineRequestEvent{selected},402))==std::vector<std::string>{"M23 fixture.nc\n"},"early EOF select");
 h.data(channel,"File opened:fixture.nc Size:100\nFile selected\nok\n",403);
 auto play=intent(K::job_start);play.path=select.path;
 check(writes(h.send(2,play,404))==std::vector<std::string>{"M24\n"},"early EOF submitted start");
 const auto terminal=h.data(channel,"ok\nDone printing file\n",405);
 for(const auto& effect:terminal)if(auto change=std::get_if<SnapshotChanged>(&effect))
  check(change->snapshot.job.state!="running","early EOF invented Running");
 run(501,"progress\n"); // original next cursor was G28.6; no real transport
}
