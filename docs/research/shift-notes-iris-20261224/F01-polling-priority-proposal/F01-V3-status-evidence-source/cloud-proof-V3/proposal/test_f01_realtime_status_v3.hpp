#pragma once
// Include only in an isolated copy of machine_tests.cpp after Harness/helpers.
// Every send/open is an intercepted typed effect: no real socket or controller.
void f01_realtime_status_v3_tests(){
 using K=MachineIntent::Kind;
 using G=MachineProfile::Generation;
 const std::string frame="<Run|MPos:1,2,3|WPos:1,2,3>";
 auto cfg_for=[](Authority& a,bool opted=true){
  auto cfg=config(a);
  cfg.profile.transport.kind=TransportConfig::Kind::websocket;
  cfg.profile.transport.url="ws://127.0.0.1:65535/command"; // no socket ever opened
  cfg.profile.capabilities["query.job_time"]=true;
  cfg.profile.capabilities["protocol.realtime_status_no_ack"]=opted;
  cfg.telemetry_policy.poll_interval_ms=100;
  cfg.telemetry_policy.stale_after_ms=3000;
  cfg.limits.read_timeout_ms=5000;
  cfg.limits.write_timeout_ms=5000;
  return cfg;
 };
 const std::vector<std::string> all{"status","position","temperature","endstops","homing","job_progress","job_time"};
 {
  PollingScheduler p;
  p.note_playback_submission();
  check(p.automatic_queries(all,true,false,false,false,true)==std::vector<std::string>({"job_time","status_realtime","job_progress","position","temperature","endstops"}),"V3 unresolved opted-in order");
  check(p.automatic_queries(all,true,false,false,true,true)==all,"V3 halted keeps original schedule eligibility");
  check(p.automatic_queries(all,true,false,true,false,true)==all,"V3 genuine idle resolves schedule latch");
  p.note_playback_submission();
  check(p.automatic_queries(all,true,false,false,false,false)==std::vector<std::string>({"job_time","job_progress","status","position","temperature","endstops"}),"V3 non-opted V2 unchanged");
 }
 {
  Authority a;
  const auto cfg=cfg_for(a);
  TelemetryStore telemetry(cfg);
  check(telemetry.observe("[GC:G21]","modal_state",10),"seed real modal fixture");
  check(telemetry.observe("Idle|MPos:4,5,6,7|WPos:4,5,6,7","status",11),"seed typed ordinary status");
  const auto old=telemetry.export_snapshot();
  check(!old.status_work_axes.empty()&&!old.status_machine_axes.empty(),"ordinary baseline has position proof");
  const auto observed=telemetry.observe(frame,"status_realtime",12);
  check(observed,"V3 accepts qualified bracket status");
  const auto current=telemetry.export_snapshot();
  check(current.machine_state=="Run"&&current.status_observed_at==12,"V3 exact new mode/time from real sample");
  check(current.status_work_axes.empty()&&current.status_machine_axes.empty(),"V3 no coordinate sample from no-modal status");
  for(const auto& axis:current.axes)check(axis.second.validity!=Measurement::Validity::known,"V3 prior coordinate is not fresh authority");
  for(const auto& axis:current.machine_axes)check(axis.second.validity!=Measurement::Validity::known,"V3 prior machine coordinate not fresh");
  for(const std::string bad:{"Run|MPos:1,2,3|WPos:1,2,3","<Run>","<<Idle|MPos:1,2,3|WPos:1,2,3>>","<Idle|MPos:1,2,3>","<Idle|MPos:1,2,3|WPos:1,2,3|WPos:1,2,3>","<Idle|MPos:1,nan,3|WPos:1,2,3>","<Bogus|MPos:1,2,3|WPos:1,2,3>"})
   check(!telemetry.observe(bad,"status_realtime",13)&&telemetry.export_snapshot().status_observed_at==12,"V3 malformed status cannot advance current evidence");
  telemetry.stale(3012);check(!telemetry.export_snapshot().status_observed_at,"V3 status expiry preserved");
  const auto disabled=cfg_for(a,false);
  TelemetryStore other(disabled);
  check(!other.observe(frame,"status_realtime",12),"V3 default profile denies realtime");
  auto serial=cfg;serial.profile.transport.kind=TransportConfig::Kind::serial;
  TelemetryStore physical_default(serial);
  check(!physical_default.observe(frame,"status_realtime",12),"V3 serial denies realtime even flag true");
  auto v1=cfg;v1.profile.firmware_generation=G::v1;
  TelemetryStore wrong_generation(v1);
  check(!wrong_generation.observe(frame,"status_realtime",12),"V3 V1 WS even opted-in denies realtime");
 }
 {
  ResponseAssembler r("status_realtime");
  const auto async=r.accept("Done printing file",G::v2,true);
  check(!async.terminal&&!async.result,"V3 EOF does not satisfy realtime query");
  auto reply=r.accept(frame,G::v2,true);
  check(reply.terminal&&reply.result&&reply.result->ok&&!reply.acknowledged,"V3 valid terminal explicitly no ACK");
  for(const std::string bad:{"ok","<Run>","garbage"}){
   ResponseAssembler fresh("status_realtime");reply=fresh.accept(bad,G::v2,false);
   check(reply.terminal&&reply.result&&!reply.result->ok&&!reply.acknowledged,"V3 wrong shape fails closed");
  }
 }
 auto started=[&](Harness& h,bool opted=true){
  auto cfg=cfg_for(h.authority,opted);
  auto service=create_machine_service(cfg);check(service.ok,"V3 fake WebSocket service");h.service=std::move(service.value);
  const auto channel=h.open();
  auto select=intent(K::job_select);select.path="/sd/fixture.nc";
  auto selected=request(1,select);selected.expected_opened_bytes=100;
  check(writes(h.dispatch(MachineRequestEvent{selected},2))==std::vector<std::string>{"M23 fixture.nc\n"},"V3 intercepted select");
  h.data(channel,"File opened:fixture.nc Size:100\nFile selected\nok\n",3);
  auto play=intent(K::job_start);play.path=select.path;
  check(writes(h.send(2,play,4))==std::vector<std::string>{"M24\n"},"V3 intercepted start");
  const auto starting=h.data(channel,"ok\n",5);
  for(const auto& e:starting)if(auto s=std::get_if<SnapshotChanged>(&e))check(s->snapshot.job.state!="running","Start ACK cannot assert Running");
  check(writes(h.dispatch(Tick{},101))==std::vector<std::string>{"progress\n"},"V3 first named query");
  auto timing=h.data(channel,"file: /sd/fixture.nc, 10 % complete, elapsed time: 00:00:01\nok\n",102);
  bool named=false;
  for(const auto& e:timing)if(auto s=std::get_if<SnapshotChanged>(&e))named|=s->snapshot.job.state=="running"&&!s->snapshot.status_observed_at;
  check(named,"V3 named timing alone is not fresh machine state");
  return channel;
 };
 auto query=[&](Harness& h,bool receipt=true){
  auto out=h.dispatch(Tick{},201);check(writes(out)==std::vector<std::string>{"?"},"V3 bare no-ACK query before M27");
  for(const auto& e:out)if(auto w=std::get_if<WebsocketSend>(&e)){
   const auto key=w->key;
   if(receipt)h.dispatch(TransportWriteCompleted{key,w->bytes.size(),DeliveryState::sent_unacknowledged},201);
   return key;
  }
  throw std::runtime_error("V3 missing WebSocket send effect");
 };
 {
  Harness h;auto channel=started(h);auto key=query(h);
  auto wrong=channel;wrong.session_id+=1;
  auto wrong_effects=h.data(wrong,frame+"\n",202);
  check(wrong_effects.size()==1&&std::holds_alternative<Diagnostic>(wrong_effects[0]),"V3 stale session cannot publish mode");
  wrong=key;wrong.request_id+=1;wrong_effects=h.data(wrong,frame+"\n",202);
  check(wrong_effects.size()==1&&std::holds_alternative<Diagnostic>(wrong_effects[0]),"V3 unmatched wire key cannot publish mode");
  const auto partial=h.data(channel,frame.substr(0,12),203);
  check(completions(partial).empty()&&!closes(partial),"V3 partial line has no terminal");
  const auto evidence=h.data(channel,frame.substr(12)+"\n",204);
  bool fresh=false;
  for(const auto& e:evidence)if(auto s=std::get_if<SnapshotChanged>(&e))
   fresh|=s->snapshot.machine_state=="Run"&&s->snapshot.job.state=="running"&&s->snapshot.status_observed_at==204&&s->snapshot.status_work_axes.empty()&&s->snapshot.status_machine_axes.empty();
  check(fresh&&completions(evidence).empty(),"V3 actual typed status+running conjunction, no user reply");
  check(writes(h.dispatch(Tick{},301))==std::vector<std::string>{"M27\n"},"V3 next ordinary query, not before status");
  const auto expired=h.dispatch(Tick{},3306);bool stale=false;
  for(const auto& e:expired)if(auto s=std::get_if<SnapshotChanged>(&e))stale|=!s->snapshot.status_observed_at;
  check(stale,"V3 blocked byte query cannot retain status forever");
 }
 for(int scenario=0;scenario<5;++scenario){
  Harness h;auto channel=started(h);auto key=query(h,scenario!=0);
  if(scenario==0)check(closes(h.data(channel,frame+"\n",202)),"V3 earlier than receipt fails closed");
  if(scenario==1)check(closes(h.data(channel,"ok\n",202)),"V3 unexpected ACK fails closed");
  if(scenario==2)check(closes(h.data(channel,"<Run>\n",202)),"V3 malformed bracket fails closed");
  if(scenario==3){check(closes(h.dispatch(Tick{},5302)),"V3 timeout retires stream");}
  if(scenario==4){
   h.data(channel,frame+"\n",202);
   check(closes(h.data(channel,frame+"\n",203)),"V3 unsolicited duplicate cannot publish status");
  }
 }
 {
  Harness h;auto channel=started(h);query(h);
  h.data(channel,frame+"\n",202);
  check(writes(h.dispatch(Tick{},301))==std::vector<std::string>{"M27\n"},"V3 next ordinary query outstanding");
  const auto late=h.data(channel,frame+"\n",302);bool retired=false;
  for(const auto& e:late)if(auto s=std::get_if<SnapshotChanged>(&e))retired|=!s->snapshot.status_observed_at;
  check(closes(late)&&retired&&completions(late).empty(),"V3 late duplicate during M27 cannot refresh state or ACK another query");
 }
 {
  Harness h;auto channel=started(h);query(h);
  auto eof=h.data(channel,"Done printing file\n",202);
  check(!closes(eof)&&writes(eof).empty(),"V3 async EOF retains query owner");
  const auto result=h.data(channel,frame+"\n",203);
  for(const auto& e:result)if(auto s=std::get_if<SnapshotChanged>(&e))
   check(s->snapshot.job.state!="running","V3 late status cannot undo actual EOF");
 }
 {
  Harness h;auto channel=started(h);query(h);
  auto alarm=h.data(channel,"ALARM: Hard limit\n",202);bool positive=false;
  for(const auto& e:alarm)if(auto s=std::get_if<SnapshotChanged>(&e))positive|=s->snapshot.machine_state=="Alarm"&&!s->snapshot.alarms.empty();
  check(positive&&!closes(alarm),"V3 async alarm positive evidence");
  auto late=h.data(channel,frame+"\n",203);bool retained=false;
  for(const auto& e:late)if(auto s=std::get_if<SnapshotChanged>(&e))retained|=!s->snapshot.alarms.empty()&&!s->snapshot.status_observed_at;
  check(closes(late)&&retained,"V3 ambiguous old nonalarm status cannot clear positive alarm");
 }
 {
  Harness h;auto channel=started(h);query(h);
  check(writes(h.send(55,intent(K::stop),202))==std::vector<std::string>{"\x18"},"V3 Stop preempts status read");
  auto late=h.data(channel,frame+"\n",203);
  check(!closes(late)&&completions(late).empty(),"V3 old status never ACKs or blocks Stop");
  auto ack=h.data(channel,"ALARM: Abort during cycle\n",204);
  const auto replies=completions(ack);
  check(replies.size()==1&&replies[0].key.request_id==55,"V3 real Stop terminal ownership preserved");
 }
 {
  Harness h;auto channel=started(h,false);
  check(writes(h.dispatch(Tick{},201))==std::vector<std::string>{"M27\n"},"V3 default WebSocket schedule unchanged");
 }
 {
  Harness h;auto channel=started(h);
  check(writes(h.send(55,intent(K::query,"status"),110))==std::vector<std::string>{"$G\n"},"V3 explicit status still requires ordinary modal query");
  check(writes(h.data(channel,"[GC:G21]\nok\n",111))==std::vector<std::string>{"get status\n"},"V3 explicit status unchanged");
 }
}
