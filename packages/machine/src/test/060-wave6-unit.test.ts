import {describe,expect,it} from 'bun:test';
import type {MachineConfig,MachineIntent,OutputMapping} from '@smoothie-control/contracts';
import {TelemetryStore} from '../telemetry_store';
import {serialize} from '../protocol/gcode_serializer';
import {parse_interface_profile} from '../interface_profile';
import {create_machine_service} from '../service';
import {effective_capabilities} from '../capabilities';
import {config,harness,writes,completions} from './harness';

/** Wave 6: override, babystep, z offset, tool and work offset intents plus extended telemetry. Protocol bytes only. */
function xyz(extra: Record<string,boolean> = {}, overrides: Partial<MachineConfig['profile']> = {}): MachineConfig {
  const base = config();
  return {...base,profile:{...base.profile,axis_map:{x:'X',y:'Y',z:'Z'},units:{x:'mm',y:'mm',z:'mm'},capabilities:{...base.profile.capabilities,override:true,'override.feed':true,'override.flow':true,babystep:true,z_offset:true,tool:true,work_offset:true,'query.job_time':true,...extra},...overrides} as MachineConfig['profile']};
}
function idle(c: MachineConfig, line = 'Idle|WPos:0,0,0'): TelemetryStore { const store = new TelemetryStore(c); store.observe('[GC:G21]','modal_state',1); store.observe(line,'status',1); return store; }
const text = (c: MachineConfig, intent: MachineIntent, store = idle(c)) => { const result = serialize(c,intent,store.export_snapshot()); return result.ok ? result.value.map(command=>command.text).join('') : result.error.code; };

describe('bounded linear jog',()=>{
  const c = xyz({}, {axis_limits:{x:{min:-5.0000007,max:5.0000007,max_feed_rate:60.0000007}}});
  const jog = {kind:'jog',axis:'x',delta:5.0000004,feed_rate:60.0000004} as const;
  it('checks a machine envelope independently of changed work offsets and later work reports',()=>{
    const bounded=xyz({'jog.machine_limits':true},{axis_limits:{x:{min:-5,max:5,max_feed_rate:60}}});
    const step={...jog,delta:1,feed_rate:60};
    expect(text(bounded,step)).toBe('busy');
    const store=idle(bounded,'Idle|MPos:5,0,0|WPos:0,0,0');
    expect(text(bounded,{...step,delta:-1},store)).toBe('busy');
    store.observe('X:0','homing',1);
    expect(text(bounded,{...step,delta:-1},store)).toBe('busy');
    store.observe('X:1','homing',1);
    const incomplete=xyz({'jog.machine_limits':true},{axis_limits:{x:{min:-5,max:5}}});
    expect(text(incomplete,{...step,delta:-1},store)).toBe('invalid_profile');
    expect(text(bounded,step,store)).toBe('out_of_range');
    store.observe('Idle|MPos:5.1,0,0|WPos:0,0,0','status',1);
    expect(text(bounded,{...step,delta:-1},store)).toBe('out_of_range');
    store.observe('Idle|MPos:5,0,0|WPos:0,0,0','status',1);
    store.observe('C: X:-5 Y:0 Z:0','position',2);
    expect(text(bounded,{...step,delta:-1},store)).toBe('$J -r X-1 F60\n');
    store.observe('Idle|WPos:0,0,0','status',3);
    expect(text(bounded,step,store)).toBe('busy');
  });
  it('accepts a command rounded within the configured bounds',()=>{
    expect(text(c,jog)).toBe('$J -r X5 F60\n');
  });
  it('rejects a command rounded outside either travel bound',()=>{
    expect(text(c,{...jog,delta:5.0000006})).toBe('out_of_range');
    expect(text(c,{...jog,delta:-5.0000006})).toBe('out_of_range');
  });
  it('rejects a feed rounded above the configured limit',()=>{
    expect(text(c,{...jog,feed_rate:60.0000006})).toBe('out_of_range');
  });
  it('requires its position to belong to the latest status observation',()=>{
    const snapshot = idle(c).export_snapshot();
    expect(serialize(c,jog,{...snapshot,timestamp:2}).ok).toBe(true);
    expect(serialize(c,jog,{...snapshot,timestamp:2,status_observed_at:2})).toMatchObject({ok:false,error:{code:'busy'}});
    const {status_observed_at: _status, ...without_status} = snapshot;
    expect(serialize(c,jog,without_status)).toMatchObject({ok:false,error:{code:'busy'}});
  });
});

describe('single-tool filament feed',()=>{
  const hotend: OutputMapping = {id:'T',kind:'heater',unit:'celsius',min:0,max:260,readable:true,tool:0,write:{on_code:'M104',parameter:'S'}};
  const build = 'feed-fixture';
  const c = xyz({'jog.extruder':true},{firmware_version:build,units:{x:'mm',y:'mm',z:'mm',T:'celsius'},output_map:[hotend]});
  const setup = parse_interface_profile('[extruder]\nprimary.enable=true', c.profile, 'fixture');
  const actual = {value:199,unit:'celsius',observed_at:100,validity:'known'} as const;
  const target = {...actual,value:200};
  const snapshot = {...idle(c).export_snapshot(),timestamp:100,connection_state:'connected' as const,job:{state:'idle'},
    temperatures:{T:actual},targets:{T:target},interface_profile:setup};
  const move = {kind:'jog',axis:'E',delta:1,feed_rate:60} as const;
  it.each([-5,-1,1,5])('should send one signed %i mm E jog on a verified hot V2',delta=>{
    const result = serialize(c,{...move,delta},snapshot,build);
    expect(result.ok && result.value.map(command=>command.text)).toEqual(['$J -r E'+delta+' F60\n']);
  });
  it('should reject stale, cold, ambiguous, busy and unsupported moves',()=>{
    for (const change of [
      {targets:{}},{targets:{T:{...target,validity:'stale' as const}}},{targets:{T:{...target,observed_at:99}}},
      {temperatures:{T:{...actual,value:22}}},{temperatures:{T:{...actual,value:180}}},
      {interface_profile:{...setup,tool_count:2}},{machine_state:'Jog'},{job:{state:'paused'}},{job:{state:'unknown'}},
    ]) expect(serialize(c,move,{...snapshot,...change},build).ok).toBe(false);
    expect(serialize(c,move,snapshot,'other').ok).toBe(false);
    expect(serialize(c,{...move,delta:10},snapshot,build).ok).toBe(false);
    expect(serialize(c,{...move,feed_rate:120},snapshot,build).ok).toBe(false);
    expect(serialize({...c,profile:{...c.profile,firmware_generation:'v1'}},move,snapshot,build).ok).toBe(false);
    expect(effective_capabilities({...c.profile,output_map:[{...hotend,readable:false}]})['jog.extruder']).toBe(false);
  });
});

describe('bounded rotary jog',()=>{
  it('advertises a bounded rotary-only profile without a linear axis',()=>{
    const c = xyz({'jog.rotary':true},{
      axis_map:{turn:'C'}, units:{turn:'degree'}, axis_limits:{turn:{min:-45,max:45,max_feed_rate:60}},
    });
    expect(effective_capabilities(c.profile)).toMatchObject({jog:true,'jog.rotary':true});
    expect(effective_capabilities({...c.profile,axis_limits:{}})).toMatchObject({jog:false,'jog.rotary':false});
  });
  for (const firmware_generation of ['v1','v2'] as const) {
    it(`requires matching controller evidence and bounds on ${firmware_generation}`,()=>{
      const build = 'rotary-fixture';
      const c = xyz({'jog.rotary':true},{
        firmware_generation, firmware_version:build, axis_map:{x:'X',turn:'A'},
        units:{x:'mm',turn:'degree'}, axis_limits:{turn:{min:-45,max:45.0000007,max_feed_rate:60.0000007}},
      });
      const payload = 'Idle|MPos:0,0,0,40';
      const status = firmware_generation === 'v1' ? `<${payload}>` : payload;
      const snapshot = idle(c,status).export_snapshot();
      expect(snapshot.status_machine_axes?.turn).toEqual({value:40,unit:'degree',validity:'known',observed_at:1});
      const jog = {kind:'jog',axis:'turn',delta:1,feed_rate:30} as const;
      const result = serialize(c,jog,snapshot,build);
      expect(result.ok && result.value[0]?.text).toBe('$J -r A1 F30\n');
      expect(serialize(c,jog,{...snapshot,timestamp:2},build).ok).toBe(true);
      const {status_observed_at: _status, ...without_status} = snapshot;
      expect(serialize(c,jog,without_status,build)).toMatchObject({ok:false,error:{code:'busy'}});
      expect(serialize(c,jog,snapshot,'other')).toMatchObject({ok:false,error:{code:'firmware_identity_mismatch'}});
      expect(serialize(c,jog,{...snapshot,status_machine_axes:{}},build)).toMatchObject({ok:false,error:{code:'busy'}});
      expect(serialize(c,{...jog,delta:5.0000006},snapshot,build)).toMatchObject({ok:false,error:{code:'out_of_range'}});
      expect(serialize(c,{...jog,feed_rate:60.0000006},snapshot,build)).toMatchObject({ok:false,error:{code:'out_of_range'}});
    });
  }
});

describe('set_override',()=>{
  it('should map feed to M220 and flow to M221 with rounded percent',()=>{
    const c = xyz();
    expect(text(c,{kind:'set_override',target:'feed',percent:120})).toBe('M220 S120\n');
    expect(text(c,{kind:'set_override',target:'flow',percent:99.6})).toBe('M221 S100\n');
  });
  it('should work while a file is running because overrides are live controls',()=>{
    const c = xyz(); expect(text(c,{kind:'set_override',target:'feed',percent:80},idle(c,'Run|WPos:0,0,0'))).toBe('M220 S80\n');
  });
  it('should require the parent and per-target capabilities',()=>{
    expect(text(xyz({override:false}),{kind:'set_override',target:'feed',percent:100})).toBe('missing_capability');
    expect(text(xyz({'override.feed':false}),{kind:'set_override',target:'feed',percent:100})).toBe('missing_capability');
    expect(text(xyz(),{kind:'set_override',target:'speed',percent:100})).toBe('missing_capability');
  });
  it('should refuse a profile that claims M221 for both flow and speed',()=>{
    expect(text(xyz({'override.speed':true}),{kind:'set_override',target:'flow',percent:100})).toBe('invalid_profile');
    expect(text(xyz({'override.speed':true,'override.flow':false}),{kind:'set_override',target:'speed',percent:100})).toBe('M221 S100\n');
  });
  it('should bound the percent and honor profile limits',()=>{
    const c = xyz();
    for (const percent of [9,201,Number.NaN,Infinity,-5]) expect(text(c,{kind:'set_override',target:'feed',percent})).toBe('out_of_range');
    expect(text(xyz({},{override_limits:{feed:{min:1,max:1000}}}),{kind:'set_override',target:'feed',percent:500})).toBe('M220 S500\n');
  });
  it('should reject invalid override limits at service creation',()=>{
    for (const limits of [{feed:{min:0}},{feed:{max:1001}},{feed:{min:300,max:200}},{bogus:{min:1}}]) expect(create_machine_service(xyz({},{override_limits:limits} as never)).ok).toBe(false);
    expect(create_machine_service(xyz({},{override_limits:{feed:{min:1,max:1000}}})).ok).toBe(true);
  });
  it('should reject unknown targets',()=>{ expect(text(xyz(),{kind:'set_override',target:'spin',percent:100} as never)).toBe('malformed_request'); });
});

describe('mapped fan switches',()=>{
  const fan=(id:string,on_code:string,off_code:string):OutputMapping=>({
    id,kind:'fan',unit:'pwm',min:0,max:255,write:{on_code,off_code,parameter:'S'},
  });
  const primary=fan('part','M106','M107');
  const secondary=fan('case','M106.1','M107.1');
  const withFans=(outputs:OutputMapping[]):MachineConfig=>xyz({set_output:true},{
    units:{x:'mm',y:'mm',z:'mm',part:'pwm',case:'pwm'},output_map:outputs,
  });
  it('sends each fan setting and off request to its configured switch',()=>{
    const config=withFans([primary,secondary]);
    expect(create_machine_service(config).ok).toBe(true);
    expect(text(config,{kind:'set_output',output_id:'part',unit:'pwm',value:128})).toBe('M106 S128\n');
    expect(text(config,{kind:'set_output',output_id:'case',unit:'pwm',value:128})).toBe('M106.1 S128\n');
    expect(text(config,{kind:'set_output',output_id:'case',unit:'pwm',value:0})).toBe('M107.1\n');
  });
  it('rejects shared addresses and mismatched off selectors',()=>{
    expect(create_machine_service(withFans([primary,fan('case','M106','M107')])).ok).toBe(false);
    expect(create_machine_service(withFans([primary,fan('case','M106.1','M107')])).ok).toBe(false);
  });
});

describe('babystep z offset tool and work offset',()=>{
  it('should serialize an incremental tool-offset babystep only while Idle',()=>{
    const c = xyz();
    expect(text(c,{kind:'set_babystep',axis:'z',delta:0.05})).toBe('G43.2 Z0.05\n');
    expect(text(c,{kind:'set_babystep',axis:'z',delta:-0.025})).toBe('G43.2 Z-0.025\n');
    expect(text(c,{kind:'set_babystep',axis:'z',delta:0.05},idle(c,'Run|WPos:0,0,0'))).toBe('busy');
  });
  it('should allow babystep during a running file only with the explicit capability',()=>{
    const store = (c: MachineConfig) => { const s = idle(c,'Run|WPos:0,0,0'); s.update({job:{state:'running'}}); return s; };
    const plain = xyz(); expect(text(plain,{kind:'set_babystep',axis:'z',delta:0.05},store(plain))).toBe('busy');
    const live = xyz({'babystep.during_job':true}); expect(text(live,{kind:'set_babystep',axis:'z',delta:0.05},store(live))).toBe('G43.2 Z0.05\n');
  });
  it('should bound babystep delta, axis and unit',()=>{
    const c = xyz();
    for (const delta of [0,1.5,-2,Number.NaN,0.0000001]) expect(text(c,{kind:'set_babystep',axis:'z',delta})).toBe('out_of_range');
    expect(text(c,{kind:'set_babystep',axis:'nope',delta:0.1})).toBe('invalid_axis');
    expect(text(xyz({},{axis_map:{x:'X',a:'A'},units:{x:'mm',a:'degree'}}),{kind:'set_babystep',axis:'a',delta:0.1})).toBe('invalid_axis');
  });
  it('should write the Z home offset as M206 within 50 mm',()=>{
    const c = xyz();
    expect(text(c,{kind:'set_z_offset',value:-1.25})).toBe('M206 Z-1.25\n');
    expect(text(c,{kind:'set_z_offset',value:50.5})).toBe('out_of_range');
    expect(text(c,{kind:'set_z_offset',value:Number.NaN})).toBe('out_of_range');
    expect(text(xyz({},{axis_map:{x:'X',y:'Y'},units:{x:'mm',y:'mm'}}),{kind:'set_z_offset',value:1})).toBe('invalid_axis');
    expect(text(c,{kind:'set_z_offset',value:1},idle(c,'Run|WPos:0,0,0'))).toBe('busy');
  });
  it('should select tools 0..255 only',()=>{
    const c = xyz();
    expect(text(c,{kind:'set_tool',tool:3})).toBe('T3\n'); expect(text(c,{kind:'set_tool',tool:255})).toBe('T255\n');
    for (const tool of [-1,256,1.5,Number.NaN]) expect(text(c,{kind:'set_tool',tool})).toBe('out_of_range');
  });
  it('should select a work coordinate system or zero axes',()=>{
    const c = xyz();
    expect(text(c,{kind:'set_work_offset',index:1})).toBe('G54\n'); expect(text(c,{kind:'set_work_offset',index:6})).toBe('G59\n');
    expect(text(c,{kind:'set_work_offset',index:7})).toBe('G59.1\n'); expect(text(c,{kind:'set_work_offset',index:9})).toBe('G59.3\n');
    expect(text(c,{kind:'set_work_offset',index:2,zero_axes:['x','y']})).toBe('G10 L20 P2 X0 Y0\n');
    for (const index of [0,10,1.5]) expect(text(c,{kind:'set_work_offset',index})).toBe('out_of_range');
    expect(text(c,{kind:'set_work_offset',index:1,zero_axes:[]})).toBe('invalid_axis');
    expect(text(c,{kind:'set_work_offset',index:1,zero_axes:['x','x']})).toBe('invalid_axis');
    expect(text(c,{kind:'set_work_offset',index:1,zero_axes:['q']})).toBe('invalid_axis');
    expect(text(c,{kind:'set_work_offset',index:1},idle(c,'Run|WPos:0,0,0'))).toBe('busy');
  });
  it('should fail closed on a stale observation',()=>{
    const c = xyz(); const store = idle(c); store.stale(1000);
    expect(text(c,{kind:'set_tool',tool:1},store)).toBe('busy');
  });
});

describe('service integration',()=>{
  it('should admit set_override and send one M220 line without an Idle requirement',()=>{
    const h = harness(xyz()); const key = h.open();
    const effects = h.send(1,{kind:'set_override',target:'feed',percent:150});
    expect(writes(effects)).toEqual(['M220 S150\n']);
    expect(completions(h.data(key,'ok\n'))[0]?.result.ok).toBe(true);
  });
  it('should reject malformed intents before authorization',()=>{
    const h = harness(xyz()); h.open();
    const done = completions(h.send(2,{kind:'set_work_offset',index:1,zero_axes:['a','b','c','d']}));
    expect(done[0]?.result.ok).toBe(false);
  });
});

describe('telemetry extensions',()=>{
  it('should read feed override, laser power and spindle speed from the status line',()=>{
    const store = new TelemetryStore(xyz());
    store.observe('Run|WPos:1,2,3|F:1000.0,1000.0,120.0|L:50.0000|S:0.5000','status',5);
    let snapshot = store.export_snapshot();
    expect(snapshot.overrides?.feed).toMatchObject({value:120,unit:'percent',validity:'known',observed_at:5});
    expect(snapshot.laser?.power).toMatchObject({value:50,unit:'percent'}); expect(snapshot.spindle).toBeUndefined();
    store.observe('Idle|WPos:1,2,3|F:1000.0,90.0|S:8000.00','status',6);
    snapshot = store.export_snapshot();
    expect(snapshot.overrides?.feed?.value).toBe(90); expect(snapshot.spindle?.speed).toMatchObject({value:8000,unit:'rpm'});
  });
  it('should retire prior readings and never report a laser setting as spindle RPM',()=>{
    const store = new TelemetryStore(xyz());
    store.observe('Run|F:100,120|S:1500','status',1);
    store.observe('Run|L:50|S:0.5','status',2);
    expect(store.export_snapshot().overrides).toBeUndefined();
    store.observe('Run|F:x,100|L:40|L:41|S:0.5','status',3);
    const invalid = store.export_snapshot();
    expect(invalid.laser).toBeUndefined();
    expect(invalid.spindle).toBeUndefined();
    expect(invalid.overrides).toBeUndefined();
    const profile = store.snapshot.interface_profile;
    if (!profile) throw new Error('Missing initial machine profile');
    store.update({interface_profile:{...profile,laser:true}});
    store.observe('Run|F:20,30,90|S:0.5','status',4);
    expect(store.export_snapshot().spindle).toBeUndefined();
    expect(store.export_snapshot().overrides?.feed?.value).toBe(90);
    store.observe('Run|L:0|S:0.5','status',5);
    expect(store.export_snapshot().laser?.power?.value).toBe(0);
    store.observe('Idle|WPos:0,0,0','status',6);
    expect(store.export_snapshot().laser).toBeUndefined();
  });
  it('should ignore malformed or duplicated extras',()=>{
    const store = new TelemetryStore(xyz());
    store.observe('Idle|WPos:0,0,0|F:1,2|F:3,4|S:x|L:999','status',1);
    const snapshot = store.export_snapshot();
    expect(snapshot.overrides).toBeUndefined(); expect(snapshot.laser).toBeUndefined(); expect(snapshot.spindle).toBeUndefined();
  });
  it('should expose temperature targets and omit the key until one is seen',()=>{
    const store = new TelemetryStore(xyz()); expect(store.export_snapshot().targets).toBeUndefined();
    store.observe('Head:20 /200','temperature',1);
    expect(store.export_snapshot().targets?.Head).toMatchObject({value:200,unit:'celsius'});
  });
  it('should parse elapsed and remaining time from the Player progress line',()=>{
    const store = new TelemetryStore(xyz());
    expect(store.observe('file: /sd/a.gcode, 42 % complete, elapsed time: 01:02:05, est time: 00:10:30','job_time',3)).toBe(true);
    const job = store.export_snapshot().job;
    expect(job.elapsed_s).toMatchObject({value:3725,unit:'second'}); expect(job.remaining_s?.value).toBe(630); expect(job.percent?.value).toBe(42);
    store.observe('file: a, 50 % complete, elapsed time: 00:00:05','job_time',4);
    expect(store.export_snapshot().job.remaining_s).toBeUndefined();
    expect(store.observe('Not currently playing','job_time',5)).toBe(true);
    expect(store.export_snapshot().job.elapsed_s).toBeUndefined();
  });
  it('does not attribute a delayed completion to a newly selected file',()=>{
    const store = new TelemetryStore(xyz());
    store.update({job:{state:'selected',path:'/sd/next.gcode'}});
    for (const line of ['Done printing file','Done printing file.']) {
      expect(store.observe(line,'status',306)).toBe(true);
      const disputed = store.export_snapshot();
      expect(disputed.job).toEqual({state:'unknown'});
      expect(disputed.capabilities['job.playback_disputed']).toBe(true);
    }
    expect(store.observe('Not SD printing','job_progress',307)).toBe(true);
    expect(store.export_snapshot().capabilities['job.playback_disputed']).toBeUndefined();
  });
  it('keeps V1 selection through an idle report without granting clearance',()=>{
    const store = new TelemetryStore(xyz({}, {firmware_generation:'v1'}));
    store.update({job:{state:'selected',path:'/sd/part.gcode'}});
    expect(store.observe('Not SD printing','job_progress',1)).toBe(true);
    expect(store.query_result('job_progress')).toMatchObject({idle_observed_at:null});
    expect(store.export_snapshot().job).toMatchObject({state:'selected',path:'/sd/part.gcode'});
  });
  it.each(['job_progress','job_time'] as const)('disputes V2 selection on a negative %s reply',kind=>{
    const store = new TelemetryStore(xyz({}, {firmware_generation:'v2'}));
    store.update({job:{state:'selected',path:'/sd/part.gcode'}});
    expect(store.observe('Not currently playing',kind,1)).toBe(true);
    expect(store.export_snapshot().job).toEqual({state:'unknown'});
    expect(store.export_snapshot().capabilities['job.playback_disputed']).toBe(true);
    expect(store.query_result('job_progress')).toMatchObject({idle_observed_at:null});
  });
  it('keeps a V2 selection at byte zero and completion through idle playback reports',()=>{
    const store = new TelemetryStore(xyz({}, {firmware_generation:'v2'}));
    store.update({job:{state:'selected',path:'/sd/part.gcode'}});
    expect(store.observe('SD printing byte 0/100','job_progress',1)).toBe(true);
    expect(store.observe('SD print is paused at 0/100','job_time',2)).toBe(true);
    expect(store.export_snapshot().job.elapsed_s).toBeUndefined();
    expect(store.export_snapshot().job).toMatchObject({state:'selected',path:'/sd/part.gcode'});
    store.observe('File selected','status',2);
    expect(store.export_snapshot().job).toEqual({state:'unknown'});
    store.observe('SD printing byte 25/100','job_progress',3);
    store.observe('Not SD printing','job_progress',4);
    expect(store.query_result('job_progress')).toMatchObject({idle_observed_at:4});
    expect(store.export_snapshot().job).toEqual({state:'unknown'});
    store.observe('Done printing file','status',5);
    expect(store.query_result('job_progress')).toMatchObject({idle_observed_at:null});
    store.observe('Not currently playing','job_progress',6);
    expect(store.export_snapshot().job.state).toBe('complete');
    expect(store.query_result('job_progress')).toMatchObject({idle_observed_at:6});
  });
  it('drops the selected path when V2 reports a different running file',()=>{
    const store = new TelemetryStore(xyz());
    store.update({job:{state:'selected',path:'/sd/part.gcode'}});
    expect(store.observe('file: /sd/other.gcode,   5.0 % complete, elapsed time: 00:00:13','job_time',3)).toBe(true);
    expect(store.export_snapshot().job.elapsed_s?.value).toBe(13);
    expect(store.export_snapshot().job.state).toBe('running');
    expect(store.export_snapshot().job.path).toBeUndefined();
    expect(store.export_snapshot().job.reported_name).toBe('/sd/other.gcode');
  });
  it('should reject impossible progress lines',()=>{
    const store = new TelemetryStore(xyz());
    expect(store.observe('file: a, 101 % complete, elapsed time: 00:00:05','job_time',1)).toBe(false);
    expect(store.observe('file: a, 5 % complete, elapsed time: 00:99:05','job_time',1)).toBe(false);
    expect(store.export_snapshot().job.elapsed_s).toBeUndefined();
  });
  it('should derive job percent and total from byte counters while both are fresh',()=>{
    const store = new TelemetryStore(xyz());
    store.observe('SD printing byte 250/1000','job_progress',2);
    const job = store.export_snapshot().job;
    expect(job.total).toMatchObject({value:1000,unit:'byte'}); expect(job.percent).toMatchObject({value:25,unit:'percent',validity:'known'});
    store.stale(2000);
    expect(store.export_snapshot().job.percent?.validity).toBe('stale');
  });
});

describe('host observation',()=>{
  it('should merge host facts into the next snapshot and stamp them with the event time',()=>{
    const h = harness(xyz());
    const effects = h.dispatch({kind:'host_observation',now_ms:7,observation:{door:'open',probe:'triggered',sd_present:true,power:{state:'on',voltage:24},network:{connected:true,ssid:'Shop',ip:'192.168.1.20',rssi:-61},fans:[{id:'part',percent:50,rpm:3000}],tool:2,work_offset:3,coolant:'on',light:'off',layer:4,layer_count:200,elapsed_s:90,remaining_s:300,overrides:{flow:95},spindle_rpm:12000}});
    const snapshot = effects.flatMap(effect=>effect.kind==='snapshot_changed'?[effect.snapshot]:[])[0]!;
    expect(snapshot.door).toBe('open'); expect(snapshot.probe).toBe('triggered'); expect(snapshot.sd_present).toBe(true);
    expect(snapshot.power).toMatchObject({state:'on',voltage:{value:24,unit:'volt',observed_at:7}});
    expect(snapshot.network).toMatchObject({connected:true,ssid:'Shop',ip:'192.168.1.20',rssi:{value:-61}});
    expect(snapshot.fans).toMatchObject([{id:'part',percent:{value:50},rpm:{value:3000}}]);
    expect(snapshot.tool?.value).toBe(2); expect(snapshot.work_offset?.value).toBe(3); expect(snapshot.coolant).toBe('on'); expect(snapshot.light).toBe('off');
    expect(snapshot.job).toMatchObject({layer:{value:4},layer_count:{value:200},elapsed_s:{value:90},remaining_s:{value:300}});
    expect(snapshot.overrides?.flow?.value).toBe(95); expect(snapshot.spindle?.speed?.value).toBe(12000);
  });
  it('should replace a group wholesale and leave unrelated keys alone',()=>{
    const h = harness(xyz());
    h.dispatch({kind:'host_observation',now_ms:1,observation:{network:{connected:true,ssid:'A',ip:'10.0.0.2',rssi:-50},door:'closed',fans:[{id:'a',percent:10},{id:'b',percent:20}]}});
    const effects = h.dispatch({kind:'host_observation',now_ms:2,observation:{network:{connected:false},fans:[{id:'c',percent:30}]}});
    const snapshot = effects.flatMap(effect=>effect.kind==='snapshot_changed'?[effect.snapshot]:[])[0]!;
    expect(snapshot.network).toEqual({connected:false}); expect(snapshot.door).toBe('closed'); expect(snapshot.fans?.map(fan=>fan.id)).toEqual(['c']);
  });
  it('should age out host facts to unknown but survive a transport loss',()=>{
    const h = harness(xyz());
    h.dispatch({kind:'host_observation',now_ms:1,observation:{door:'open',sd_present:true,network:{connected:true,ssid:'A'}}});
    const key = h.open();
    h.dispatch({kind:'transport_closed',key,now_ms:2});
    let snapshot = (h.service as unknown as {telemetry:TelemetryStore}).telemetry.export_snapshot();
    expect(snapshot.door).toBe('open');
    const effects = h.dispatch({kind:'tick',now_ms:500});
    snapshot = effects.flatMap(effect=>effect.kind==='snapshot_changed'?[effect.snapshot]:[])[0] ?? (h.service as unknown as {telemetry:TelemetryStore}).telemetry.export_snapshot();
    expect(snapshot.door).toBe('unknown'); expect(snapshot.sd_present).toBeNull(); expect(snapshot.network).toEqual({connected:null});
  });
  it('should reject out-of-range or unknown observation fields with a diagnostic and no state change',()=>{
    const h = harness(xyz());
    const bad: unknown[] = [{door:'ajar'},{tool:300},{work_offset:0},{network:{connected:true,ssid:'\u0001'}},{network:{connected:true,ip:'not an ip!'}},{network:{connected:true,rssi:5}},{overrides:{feed:0}},{overrides:{bogus:1}},{fans:Array.from({length:9},(_,i)=>({id:`f${i}`,percent:1}))},{fans:[{id:'a',percent:1},{id:'a',percent:2}]},{fans:[{id:'1bad',percent:1}]},{laser_power:101},{elapsed_s:-1},{layer:1.5},{extra:1},null];
    for (const observation of bad) {
      const effects = h.dispatch({kind:'host_observation',now_ms:1,observation:observation as never});
      expect(effects.some(effect=>effect.kind==='diagnostic')).toBe(true);
    }
    const state = (h.service as unknown as {telemetry:TelemetryStore}).telemetry.export_snapshot();
    expect(state.door).toBeUndefined(); expect(state.fans).toBeUndefined();
  });
});
