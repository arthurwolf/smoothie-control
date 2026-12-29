import {describe,expect,it} from 'bun:test';
import {TelemetryStore} from '../telemetry_store';
import {serialize} from '../protocol/gcode_serializer';
import {ResponseAssembler} from '../protocol/response_assembler';
import {config,harness,writes,completions} from './harness';

describe('firmware identity evidence', () => {
  /** Drive a fresh verified V2 serial session to the first configuration byte. */
  function start_discovery() {
    const base = config('v2');
    const h = harness({...base,profile:{...base.profile,capabilities:{...base.profile.capabilities,
      'query.firmware_identity':true,'query.machine_config':true,'query.machine_config.manual_idle':true}}});
    const channel = h.open();
    const read = {kind:'query',query_kind:'machine_config'} as const;
    expect(completions(h.send(1,read,2))[0]).toMatchObject({delivery_state:'not_sent',result:{ok:false}});
    expect(writes(h.send(2,{kind:'query',query_kind:'firmware_identity'},3))).toEqual(['M115\n']);
    h.data(channel,'FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:fixture-build, PROTOCOL_VERSION:1.0\nok\n',4);
    expect(writes(h.send(3,{kind:'query',query_kind:'status'},5))).toEqual(['$G\n']);
    expect(writes(h.data(channel,'[GC:G21 G90 G54]\nok\n',5))).toEqual(['get status\n']);
    h.data(channel,'Idle|MPos:0,0,0\nok\n',6);
    expect(completions(h.send(4,read,7))[0]).toMatchObject({delivery_state:'not_sent',result:{ok:false}});
    expect(writes(h.send(5,{kind:'query',query_kind:'job_progress'},8))).toEqual(['M27\n']);
    h.data(channel,'Not currently playing\nok\n',9);
    const requested = h.send(6,read,10);
    expect(writes(requested)).toEqual(['cat /sd/config.ini -d\n']);
    const wire = requested.find(effect=>effect.kind==='write_bytes');
    if (!wire || wire.kind!=='write_bytes') throw Error('Missing configuration request');
    h.dispatch({kind:'transport_write_completed',key:wire.key,accepted_bytes:wire.bytes.length,
      delivery_state:'sent_unacknowledged',now_ms:10});
    return {h,channel,read};
  }
  it.each(['Welcome to Smoothie','start','Smoothie v2','ALARM: Abort during cycle','!!','Entering Alarm/Halt state'])(
    'should retire partial discovery after %s',line=>{
      const {h,channel} = start_discovery();
      const effects = h.data(channel,'[laser]\nenable = true\n'+line+'\n\x1a',11);
      expect(completions(effects)[0]).toMatchObject({key:{request_id:6},result:{ok:false}});
      expect(effects.some(effect=>effect.kind==='close_transport')).toBe(true);
      expect(writes(effects)).toEqual([]);
      expect(JSON.stringify(effects)).not.toContain('enable = true');
    });
  it.each(['cat aborted','File not found: /sd/config.ini','[laser]\nnot-a-record\n\x1a'])(
    'should refuse an incomplete or invalid discovery reply %s',line=>{
      const {h,channel} = start_discovery();
      const effects = h.data(channel,line+'\n',11);
      expect(completions(effects)[0]).toMatchObject({key:{request_id:6},result:{ok:false}});
      expect(writes(effects)).toEqual([]);
    });
  it('should retain the configuration read during the firmware delay and accept a split terminator',()=>{
    const {h,channel} = start_discovery();
    const waiting = h.data(channel,'you have 5 seconds to initiate the upload command on the host...\n',12);
    expect(completions(waiting)).toEqual([]);
    const tick = h.dispatch({kind:'tick',now_ms:5012});
    expect(writes(tick)).toEqual([]);
    expect(tick.some(e=>e.kind==='close_transport')).toBe(false);
    expect(completions(h.data(channel,'[extruder]\nhotend.enable = true\n[temperature control]\nbed.enable = true',5013))).toEqual([]);
    const done = completions(h.data(channel,'\x1a',5014));
    expect(done[0]).toMatchObject({key:{request_id:6},result:{ok:true,value:{extruder:true,heated_bed:true,status:'ready'}}});
    expect(JSON.stringify(done)).not.toContain('hotend.enable');
    expect(writes(h.send(7,{kind:'query',query_kind:'job_progress'},5015))).toEqual(['M27\n']);
  });
  it('should reject cumulative response overflow even when each USB chunk fits',()=>{
    const {h,channel} = start_discovery();
    const chunk = ';'+'x'.repeat(2047)+'\n';
    expect(completions(h.data(channel,chunk,11))).toEqual([]);
    const effects = h.data(channel,chunk+'\x1a',12);
    expect(completions(effects)[0]).toMatchObject({result:{ok:false,error:{code:'outcome_unknown'}}});
    expect(effects.find(effect=>effect.kind==='diagnostic')).toMatchObject({error:{code:'receive_overflow'}});
    expect(effects.some(e=>e.kind==='close_transport')).toBe(true);
    expect(writes(effects)).toEqual([]);
  });
  it('should not replay a configuration read after a lost terminator',()=>{
    const {h,channel} = start_discovery();
    h.data(channel,'[laser]\nenable = true\n',11);
    const effects = h.dispatch({kind:'tick',now_ms:15011});
    expect(completions(effects)[0]).toMatchObject({result:{ok:false,error:{code:'outcome_unknown'}}});
    expect(effects.find(effect=>effect.kind==='diagnostic')).toMatchObject({error:{code:'deadline_expired'}});
    expect(effects.some(e=>e.kind==='close_transport')).toBe(true);
    expect(writes(effects)).toEqual([]);
    expect(writes(h.data(channel,'\x1a',15012))).toEqual([]);
  });
  it('should read V2 configuration only on request with verified firmware and current idle reports',()=>{
    const {h,channel,read} = start_discovery();
    const result = h.data(channel,'[laser]\nenable = true\n\x1a',11);
    expect(completions(result)[0]).toMatchObject({result:{ok:true,value:{laser:true,status:'ready'}}});
    expect(completions(h.send(7,read,111))[0]).toMatchObject({delivery_state:'not_sent',result:{ok:false}});
  });
  it('should read only the fixed installation marker from a V2 controller', () => {
    const base = config('v2');
    const h = harness({...base, profile:{...base.profile,
      capabilities:{...base.profile.capabilities,'query.installation_identity':true}}});
    const channel = h.open();
    const identifier = '626f1b82d25d354c2080f7ca681e0855';
    expect(writes(h.send(10,{kind:'query',query_kind:'installation_identity'})))
      .toEqual(['cat /sd/www/sc-installation-id.txt 1\n']);
    const replies = completions(h.data(channel,'sc-installation-v1:' + identifier + '\n'));
    expect(replies).toHaveLength(1);
    expect(replies[0]).toMatchObject({key:{request_id:10},delivery_state:'acknowledged',
      result:{ok:true,value:{installation_id:identifier}}});
  });

  for (const [generation, name] of [['v1', 'Smoothieware'], ['v2', 'Smoothieware2']] as const) {
    it(`requires one matching ${generation} build report before acknowledgment`, () => {
      const line = `FIRMWARE_NAME:${name}, FIRMWARE_VERSION:fixture-build, PROTOCOL_VERSION:1.0`;
      const report = new ResponseAssembler('firmware_identity');
      expect(report.accept(line, generation, false).terminal).toBe(false);
      expect(report.copy().accept('ok', generation, false).result).toEqual({
        ok:true, value:{generation, firmware_version:'fixture-build'},
      });
      expect(new ResponseAssembler('firmware_identity').accept('ok', generation, false).result)
        .toMatchObject({ok:false, error:{code:'malformed_response'}});
      report.accept(line, generation, false);
      expect(report.accept('ok', generation, false).result)
        .toMatchObject({ok:false, error:{code:'malformed_response'}});
      const other = generation === 'v1' ? 'v2' : 'v1';
      const mismatch = new ResponseAssembler('firmware_identity');
      mismatch.accept(line, other, false);
      expect(mismatch.accept('ok', other, false).result)
        .toMatchObject({ok:false, error:{code:'firmware_identity_mismatch'}});
    });

    it(`retires a pinned ${generation} connection after a conflicting or absent build`, () => {
      const base = config(generation);
      const capabilities = {...base.profile.capabilities,'query.firmware_identity.require_match':true};
      expect(()=>harness({...base,profile:{...base.profile,capabilities}})).toThrow('invalid_profile');
      const profile = {...base.profile,firmware_version:'fixture',capabilities};
      expect(()=>harness({...base,profile})).toThrow('invalid_profile');
      for (const missing of [false,true]) {
        const h = harness({...base,profile:{...profile,capabilities:{...capabilities,'query.firmware_identity':true}}});
        const channel = h.open();
        const query = {kind:'query',query_kind:'firmware_identity'} as const;
        const prefix = 'FIRMWARE_NAME:' + name + ', FIRMWARE_VERSION:';
        expect(writes(h.send(2, query, 2))).toEqual(['M115\n']);
        expect(completions(h.data(channel, prefix + 'fixture\nok\n', 3))[0]?.result.ok).toBe(true);
        expect(writes(h.send(3, query, 4))).toEqual(['M115\n']);
        const queued = h.send(4, {kind:'query',query_kind:'temperature'}, 5);
        expect(writes(queued)).toEqual([]);
        expect(completions(queued)).toEqual([]);
        const effects = h.data(channel, missing ? 'ok\n' : prefix + 'other\nok\n', 6);
        expect(writes(effects)).toEqual([]);
        expect(effects.some(e => e.kind === 'close_transport')).toBe(true);
        expect(completions(effects)[0]?.result).toMatchObject({ok:false,error:{code:missing?'malformed_response':'firmware_version_mismatch'}});
        expect(completions(effects)[1]).toMatchObject({key:{request_id:4},delivery_state:'not_sent',result:{ok:false}});
      }
    });

    it(`publishes ${generation} rotary support only while the connected build matches`, () => {
      const base = config(generation);
      const h = harness({...base, profile:{...base.profile, firmware_version:'fixture-build',
        axis_map:{turn:'A'}, units:{turn:'degree'},
        axis_limits:{turn:{min:-45,max:45,max_feed_rate:60}},
        capabilities:{...base.profile.capabilities,'query.firmware_identity':true,'jog.rotary':true}}});
      const channel = h.open();
      const observeBuild = (id: number, version: string, timestamp: number) => {
        expect(writes(h.send(id,{kind:'query',query_kind:'firmware_identity'},timestamp))).toEqual(['M115\n']);
        return h.data(channel,`FIRMWARE_NAME:${name}, FIRMWARE_VERSION:${version}\nok\n`,timestamp+1)
          .find(effect=>effect.kind==='snapshot_changed')?.snapshot.capabilities;
      };
      expect(observeBuild(10,'other-build',2)).toMatchObject({'jog.rotary':false});
      expect(observeBuild(11,'fixture-build',4)).toMatchObject({jog:true,'jog.rotary':true});
      expect(observeBuild(12,'other-build',6)).toMatchObject({'jog.rotary':false});
    });
  }
});

it('uses an external timing name to reject a stale Pause without authorizing Cancel', () => {
  const base = config();
  const h = harness({...base, profile:{...base.profile,capabilities:{...base.profile.capabilities,'query.job_time':true}}});
  const channel = h.open();
  h.send(1,{kind:'query',query_kind:'job_time'});
  const report = h.data(channel,'file: /sd/ext.nc, 20 % complete, elapsed time: 00:00:01\nok\n');
  const job = report.find(effect=>effect.kind==='snapshot_changed')?.snapshot.job;
  expect(job?.reported_name).toBe('/sd/ext.nc');
  expect(job?.path).toBeUndefined();
  expect(writes(h.send(2,{kind:'job_cancel',path:'/sd/ext.nc'}))).toEqual([]);
  h.send(3,{kind:'query',query_kind:'job_time'});
  expect(writes(h.send(4,{kind:'job_pause'}))).toEqual([]);
  const changed = h.data(channel,'file: /sd/other.nc, 2 % complete, elapsed time: 00:00:02\nok\n');
  expect(writes(changed)).toEqual([]);
  expect(completions(changed)).toContainEqual(expect.objectContaining({
    key:{session_id:1,request_id:4},delivery_state:'not_sent',
    result:expect.objectContaining({ok:false,error:expect.objectContaining({code:'selection_changed'})}),
  }));
});

it.each(['G54 G21','G55 G21','G54 G20','G21','G54 G20 G21','G55 G21]\n[GC:G54 G21','G54 G55 G21','','File selected'])('rechecks the queued origin against %s', modal => {
  const base = config();
  const h = harness({...base,profile:{...base.profile,capabilities:{...base.profile.capabilities,work_offset:true}}});
  const channel = h.open();
  h.send(1,{kind:'query',query_kind:'status'});
  h.data(channel,'[GC:G54 G21]\nok\n');
  h.data(channel,'<Idle|WPos:10,0,0>\nok\n');
  expect(writes(h.send(2,{kind:'query',query_kind:'modal_state'}))).toEqual(['$G\n']);
  const queued = h.send(3,{kind:'set_work_offset',index:1,zero_axes:['linear']});
  expect(writes(queued)).toEqual([]);
  expect(completions(queued)).toEqual([]);
  const report = modal === 'File selected' ? 'File selected\n' : modal ? '[GC:'+modal+']\n' : '';
  const result = h.data(channel,report+'ok\n');
  expect(writes(result)).toEqual(modal==='G54 G21' ? ['G10 L20 P1 X0\n'] : []);
  if (modal!=='G54 G21') expect(completions(result).find(e=>e.key.request_id===3)).toMatchObject({
    delivery_state:'not_sent',result:{ok:false,error:{code:'selection_changed'}},
  });
});

it.each(['File selected','Done printing file','Done printing file.'])('keeps %s disputed when the previous abort is acknowledged', event => {
  const base = config();
  const h = harness({...base, profile:{...base.profile, capabilities:{...base.profile.capabilities, 'query.job_time':true}}});
  const channel = h.open();
  h.send(2,{kind:'job_select',path:'/sd/reviewed.nc'});
  h.data(channel,'File selected\nok\n');
  h.send(3,{kind:'query',query_kind:'job_time'});
  h.data(channel,'file: /sd/reviewed.nc, 20 % complete, elapsed time: 00:00:01\nok\n');
  expect(writes(h.send(4,{kind:'job_cancel'}))).toEqual(['abort\n']);
  const late = h.data(channel,event+'\nok\n');
  expect(late.find(effect=>effect.kind==='snapshot_changed')).toMatchObject({
    snapshot:{job:{state:'unknown'},capabilities:{'job.playback_disputed':true}},
  });
  expect(writes(h.send(5,{kind:'job_select',path:'/sd/reviewed.nc'}))).toEqual([]);
});

it.each(['explicit cancel','implicit cancel','pause'])('rejects %s when playback changes before handoff', (action) => {
  const base = config();
  const h = harness({...base, profile:{...base.profile, capabilities:{...base.profile.capabilities, 'query.job_time':true}}});
  const channel = h.open();
  expect(writes(h.send(6, {kind:'job_cancel'}))).toEqual([]);
  expect(writes(h.send(5, {kind:'job_select', path:'/sd/reviewed.nc'}))).toEqual(['M23 reviewed.nc\n']);
  h.data(channel, 'File selected\nok\n');
  h.send(1, {kind:'query', query_kind:'job_time'});
  h.data(channel, 'file: /sd/reviewed.nc, 20 % complete, elapsed time: 00:00:01\nok\n');
  expect(writes(h.send(2, {kind:'query', query_kind:'job_time'}))).not.toEqual([]);
  expect(writes(h.send(3, action === 'pause' ? {kind:'job_pause'} :
    action === 'explicit cancel' ? {kind:'job_cancel', path:'/sd/reviewed.nc'} : {kind:'job_cancel'}))).toEqual([]);
  const changed = h.data(channel, 'file: /sd/replacement.nc, 1 % complete, elapsed time: 00:00:02\nok\n');
  expect(writes(changed)).toEqual([]);
  expect(completions(changed)).toContainEqual(expect.objectContaining({
    key: {session_id:1, request_id:3}, delivery_state:'not_sent',
    result: expect.objectContaining({ok:false, error:expect.objectContaining({code:'selection_changed'})}),
  }));
});

/** Fixtures represent protocol bytes only, never live or product telemetry. */
describe('machine diversity and field freshness',()=>{
  it('should reject malformed absolute targets and require explicit coordinated capability', () => {
    const h = harness(config('v1'));
    h.open();
    const target = {x:10,y:15,origin_x:0,origin_y:0,session_id:1,work_offset:1};
    for (const [id, absolute_target, code] of [
      [2,{...target,x:NaN},'malformed_request'],
      [3,{...target,work_offset:0},'malformed_request'],
      [4,target,'missing_capability'],
    ] as const) {
      const effects = h.send(id,{kind:'move_absolute_xy',absolute_target,feed_rate:120});
      expect(writes(effects)).toEqual([]);
      expect(completions(effects)[0]).toMatchObject({delivery_state:'not_sent',result:{ok:false,error:{code}}});
    }
  });
  for (const generation of ['v1', 'v2'] as const) {
    it(`should keep ${generation} work position from one status frame`, () => {
      const base = config(generation);
      const store = new TelemetryStore({...base, profile:{
        ...base.profile, axis_map:{x:'X', y:'Y'}, units:{x:'mm', y:'mm'},
        axis_limits:{x:{min:-20,max:150}, y:{max:90}},
      }});
      const work = () => store.export_snapshot().status_work_axes;
      store.observe('[GC:G21]', 'modal_state', 1);
      expect(store.observe('<Run|WPos:10,20,0>', 'status', 2)).toBe(true);
      expect(work()).toMatchObject({
        x:{value:10, observed_at:2, unit:'controller_length', validity:'unknown'},
        y:{value:20, observed_at:2, unit:'controller_length', validity:'unknown'},
      });
      store.observe('<Idle|WPos:10,20,0|MPos:30,40,0>', 'status', 2);
      expect(store.export_snapshot().status_machine_axes?.x)
        .toMatchObject({value:30, observed_at:2, unit:'mm', validity:'known'});
      store.observe('<Idle|WPos:10,20,0>', 'status', 2);
      expect(store.export_snapshot().machine_axes?.x?.value).toBe(30);
      expect(store.export_snapshot().status_machine_axes).toEqual({});
      store.observe('X:99 Y:98', 'position', 3);
      expect(store.export_snapshot().axes.x?.value).toBe(99);
      expect(work()?.x?.value).toBe(10);
      expect(store.export_snapshot()).toMatchObject({timestamp:3, status_observed_at:2});
      expect(store.copy().export_snapshot().status_observed_at).toBe(2);
      store.observe('<Run|WPos:11>', 'status', 4);
      expect(work()?.y).toBeUndefined();
      store.observe('<Run|WPos:11,20|WPos:12,21>', 'status', 5);
      expect(work()).toEqual({});
      store.observe('<Idle|WPos:15,25,0>', 'status', 6);
      expect(store.copy().export_snapshot().status_work_axes?.y)
        .toMatchObject({value:25, observed_at:6, unit:'mm', validity:'known'});
      store.stale(7, true);
      expect(work()).toEqual({});
      expect(store.export_snapshot().status_observed_at).toBeUndefined();
      store.observe('[GC:G21]', 'modal_state', 8);
      store.observe('<Idle|WPos:15,25,0>', 'status', 9);
      store.invalidate_motion();
      expect(work()).toEqual({});
      expect(store.export_snapshot().status_observed_at).toBeUndefined();
      store.observe('ALARM:fixture', 'status', 10);
      expect(work()).toEqual({});
      store.observe('<Run|WPos:18,28,0>', 'status', 11);
      expect(work()?.x?.validity).toBe('unknown');
      store.stale(111);
      expect(work()).toEqual({});
      expect(store.export_snapshot().configured_axis_limits)
        .toEqual({x:{min:-20,max:150}, y:{max:90}});
    });
  }
  it('should convert modal XYZ units while retaining rotary actuator degrees',()=>{
    const store=new TelemetryStore(config());store.observe('[GC:G20 G90]','modal_state',1);
    expect(store.observe('Idle|WPos:1,2,3,4|MPos:2,3,4,90','status',2)).toBe(true);
    expect(store.export_snapshot().axes.linear).toMatchObject({value:25.4,unit:'mm',validity:'known',observed_at:2});
    expect(store.export_snapshot().machine_axes?.rotary).toMatchObject({value:90,unit:'degree',validity:'known'});
    expect(store.export_snapshot().axes.rotary?.validity).toBe('unknown');
  });
  it('should refuse to infer XYZ units during a running file',()=>{
    const store=new TelemetryStore(config());store.observe('[GC:G21]','modal_state',1);
    store.observe('Run|WPos:10,0,0','status',2);
    expect(store.export_snapshot().axes.linear).toMatchObject({value:10,unit:'controller_length',validity:'unknown'});
  });
  it('should expose only one unambiguous work coordinate frame from a modal reply', () => {
    const store = new TelemetryStore(config());
    store.observe('[GC:G0 G55 G17 G21 G90]', 'modal_state', 1);
    expect(store.origin_context()).toBe('mm:2');
    expect(store.export_snapshot().work_offset).toMatchObject({value:2,unit:'index',observed_at:1});
    store.observe('[GC:G54 G55 G21]', 'modal_state', 2);
    expect(store.origin_context()).toBeUndefined();
    expect(store.export_snapshot().work_offset).toBeUndefined();
    store.observe('[GC:G59 G21]', 'modal_state', 3);
    expect(store.export_snapshot().work_offset?.value).toBe(6);
    store.observe('[GC:G21]', 'modal_state', 4);
    expect(store.export_snapshot().work_offset).toBeUndefined();
    store.extras.work_offset = {value:2,unit:'wcs',observed_at:4,validity:'known'};
    expect(store.origin_context()).toBe('mm:2');
    store.extras.work_offset = {...store.extras.work_offset,unit:'mm'};
    expect(store.origin_context()).toBeUndefined();
  });
  it('should age each observation independently without transport receipts refreshing it',()=>{
    const store=new TelemetryStore(config());store.observe('Head:20 /200','temperature',1);store.observe('Bed:30 /60','temperature',50);
    store.stale(101);expect(store.export_snapshot().temperatures.Head?.validity).toBe('stale');
    expect(store.export_snapshot().temperatures.Bed?.validity).toBe('known');
    expect(store.query_result('temperature')).toMatchObject({target:{Head:{value:200},Bed:{value:60}}});
  });
  it('should not treat endstop pins or accepted home commands as homing proof',()=>{
    const store=new TelemetryStore(config());store.observe('X_min:1','endstops',1);
    expect(store.export_snapshot().endstops?.X_min).toBe('triggered');expect(store.export_snapshot().homed?.linear).toBe('unknown');
    store.observe('X:1 A:0','homing',2);expect(store.export_snapshot().homed).toEqual({linear:'known_homed',rotary:'known_unhomed'});
  });
  it('should require new homing evidence when a controller alarm clears', () => {
    for (const alarm of ['!!', 'ALARM:1', 'Alarm:2|MPos:0,0,0,0']) {
      const store = new TelemetryStore(config());
      store.observe('X:1 A:1', 'homing', 1);
      expect(store.observe(alarm, 'status', 2)).toBe(true);
      expect(store.export_snapshot().homed?.linear).toBe('unknown');
      store.observe('X:1 A:1', 'homing', 3);
      store.observe('Idle|MPos:0,0,0,0', 'status', 4);
      expect(store.export_snapshot().homed?.rotary).toBe('unknown');
      store.observe('X:1 A:0', 'homing', 5);
      expect(store.export_snapshot().homed?.linear).toBe('known_homed');
    }
  });
  it.each(['v1', 'v2'] as const)('should withhold incomplete homing reports on %s', generation => {
    const h = harness(config(generation));
    const channel = h.open();
    const query = (id: number): void => {
      expect(writes(h.send(id,{kind:'query',query_kind:'homing'},id))).toEqual(['G28.6\n']);
    };
    const report = (line: string, at: number) => h.data(channel,line,at)
      .find(effect => effect.kind === 'snapshot_changed')?.snapshot.homed;
    const unknown = {linear:'unknown',rotary:'unknown'} as const;
    query(2);
    expect(report('X:1 A:1\n',3)).toEqual(unknown);
    expect(report('ok\n',4)).toEqual({linear:'known_homed',rotary:'known_homed'});
    query(5);
    expect(report('X:0\nok\n',6)).toEqual({linear:'known_unhomed',rotary:'unknown'});
    query(7);
    expect(report('X:0\nX:1\nok\n',8)).toEqual(unknown);
    query(9);
    expect(report('X:1\nerror: rejected\nok\n',10)).toEqual(unknown);
    query(11);
    expect(report('ok X:1 A:0\n',12)).toEqual({linear:'known_homed',rotary:'known_unhomed'});
  });
  it('should emit relative mm jog without changing modal positioning',()=>{
    const c=config();const store=new TelemetryStore(c);store.observe('[GC:G21]','modal_state',1);store.observe('Idle|WPos:10,0,0','status',1);
    expect(serialize(c,{kind:'jog',axis:'linear',delta:-2,feed_rate:120},store.export_snapshot())).toMatchObject({ok:true,value:[{text:'$J -r X-2 F120\n'}]});
    expect(serialize(c,{kind:'jog',axis:'rotary',delta:2,feed_rate:120},store.export_snapshot()).ok).toBe(false);
  });
  it.each([102, 103])('should check homing age again at jog handoff at %d ms', at => {
    const base = config('v2');
    const h = harness({...base, profile:{...base.profile,
      capabilities:{...base.profile.capabilities,'jog.machine_limits':true},
      axis_limits:{linear:{min:0,max:20,max_feed_rate:120}}}});
    const channel = h.open();
    h.send(2,{kind:'query',query_kind:'homing'},2);
    h.data(channel,'X:1\n',3);
    h.data(channel,'ok\n',12);
    h.send(3,{kind:'query',query_kind:'status'},80);
    h.data(channel,'[GC:G21]\nok\n',81);
    h.data(channel,'Idle|MPos:10,0,0\nok\n',82);
    h.send(4,{kind:'query',query_kind:'status'},90);
    h.data(channel,'[GC:G21]\nok\n',91);
    const queued = h.send(5,{kind:'jog',axis:'linear',delta:5,feed_rate:120},92);
    expect(writes(queued)).toEqual([]);
    expect(completions(queued)).toEqual([]);
    const effects = h.data(channel,'Idle|MPos:10,0,0\nok\n',at);
    expect(writes(effects)).toEqual(at === 102 ? ['$J -r X5 F120\n'] : []);
    if (at === 103) expect(completions(effects).find(e => e.key.request_id === 5))
      .toMatchObject({delivery_state:'not_sent',result:{ok:false,error:{code:'busy'}}});
  });
  it('should recheck the travel limit before handing off a queued jog', () => {
    const base = config('v1');
    const h = harness({...base, profile:{...base.profile, axis_limits:{linear:{min:0,max:20}}}});
    const channel = h.open();
    expect(writes(h.send(3,{kind:'query',query_kind:'status'},2))).toEqual(['$G\n']);
    expect(writes(h.data(channel,'[GC:G21]\nok\n',3))).toEqual(['get status\n']);
    h.data(channel,'<Idle|WPos:10,0,0>\nok\n',4);
    expect(writes(h.send(4,{kind:'query',query_kind:'status'},5))).toEqual(['$G\n']);
    expect(writes(h.data(channel,'[GC:G21]\nok\n',5))).toEqual(['get status\n']);
    const queued = h.send(5,{kind:'jog',axis:'linear',delta:5,feed_rate:120},6);
    expect(writes(queued)).toEqual([]);
    expect(completions(queued)).toEqual([]);
    const changed = h.data(channel,'<Idle|WPos:18,0,0>\nok\n',7);
    expect(writes(changed)).toEqual([]);
    expect(completions(changed).find(effect=>effect.key.request_id===5))
      .toMatchObject({delivery_state:'not_sent',result:{ok:false,error:{code:'out_of_range'}}});
  });
  it.each([
    ['machine upper endpoint','<Idle|WPos:13,23,0|MPos:23,43,0>',['$J -r X12 Y7 F120\n'],120,'busy',30],
    ['machine upper overflow','<Idle|WPos:13,23,0|MPos:23,43,0>',[],120,'out_of_range',30.1],
    ['machine lower endpoint','<Idle|WPos:13,23,0|MPos:23,43,0>',['$J -r X12 Y-43 F120\n'],120,'busy',-20],
    ['machine lower overflow','<Idle|WPos:13,23,0|MPos:23,43,0>',[],120,'out_of_range',-20.1],
    ['machine rounding','<Idle|WPos:13,23.0000002,0|MPos:23,43.0000002,0>',[],120,'out_of_range',29.9999999],
    ['machine origin tolerance','<Idle|WPos:13,23,0|MPos:23,43.005,0>',[],120,'out_of_range',30],
    ['same origin','<Idle|WPos:13,23,0|MPos:23,43,0>',['$J -r X12 Y7 F120\n'],120,'busy',undefined],
    ['feed rounded within limit','<Idle|WPos:13,23,0|MPos:23,43,0>',['$J -r X12 Y7 F120\n'],120.0000004,'busy',undefined],
    ['feed rounded above limit','<Idle|WPos:13,23,0|MPos:23,43,0>',[],120.0000008,'out_of_range',undefined],
    ['changed origin','<Idle|WPos:13,23,0|MPos:24,43,0>',[],120,'busy',undefined],
    ['missing machine position','<Idle|WPos:13,23,0>',[],120,'busy',undefined],
    ['active motion','<Run|WPos:13,23,0|MPos:23,43,0>',[],120,'busy',undefined],
  ] as const)('should use the final paired position with %s', (_case, status, expected, feed_rate, error, machine_y: number | undefined) => {
    const base = config('v1');
    const h = harness({...base, profile:{...base.profile, firmware_version:'fixture-build',
      axis_map:{x:'X',y:'Y'}, units:{x:'mm',y:'mm'},
      axis_limits:{x:{min:0,max:50,max_feed_rate:121},y:{min:0,max:50,max_feed_rate:120.0000008}},
      capabilities:{...base.profile.capabilities,'query.firmware_identity':true,move_absolute_xy:true,'jog.machine_limits':machine_y !== undefined}}});
    const channel = h.open();
    const target = {x:25,y:machine_y ?? 30,origin_x:10,origin_y:20,session_id:channel.session_id,work_offset:1};
    const intent = {kind:'move_absolute_xy',absolute_target:target,feed_rate} as const;
    expect(completions(h.send(2,intent))[0]?.result).toMatchObject({ok:false,error:{code:'firmware_identity_mismatch'}});
    h.send(3,{kind:'query',query_kind:'firmware_identity'},2);
    h.data(channel,'FIRMWARE_NAME:Smoothieware, FIRMWARE_VERSION:fixture-build\nok\n',3);
    if (machine_y !== undefined) {
      expect(writes(h.send(7,{kind:'query',query_kind:'homing'},4))).toEqual(['G28.6\n']);
      h.data(channel,'X:1 Y:1\nok\n',4);
    }
    h.send(4,{kind:'query',query_kind:'status'},5);
    h.data(channel,'[GC:G54 G21]\nok\n',6);
    h.data(channel,'<Idle|WPos:10,20,0|MPos:20,40,0>\nok\n',7);
    h.send(5,{kind:'query',query_kind:'status'},8);
    h.data(channel,'[GC:G54 G21]\nok\n',9);
    const admission = h.send(6,intent,10);
    expect(writes(admission)).toEqual([]);
    if (error === 'busy') expect(completions(admission)).toEqual([]);
    const handoff = h.data(channel,status+'\nok\n',11);
    expect(writes(handoff)).toEqual([...expected]);
    if (!expected.length) expect(completions([...admission,...handoff]).find(effect=>effect.key.request_id===6))
      .toMatchObject({delivery_state:'not_sent',result:{ok:false,error:{code:error}}});
  });
  it('should scale configured Switch output without inventing readback',()=>{
    const base=config();const c={...base,profile:{...base.profile,capabilities:{...base.profile.capabilities,set_output:true},units:{...base.profile.units,laser:'normalized'},output_map:[{id:'laser',kind:'spindle' as const,unit:'normalized',min:0,max:1,write:{on_code:'M3',off_code:'M5',parameter:'S' as const}}]}};
    const store=new TelemetryStore(c);
    expect(serialize(c,{kind:'set_output',output_id:'laser',unit:'normalized',value:0.25},store.export_snapshot())).toMatchObject({ok:true,value:[{text:'M3 S25\n'}]});
    expect(store.export_snapshot().outputs.laser).toMatchObject({value:null,validity:'unknown'});
    expect(serialize(c,{kind:'set_output',output_id:'laser',unit:'normalized',value:2},store.export_snapshot()).ok).toBe(false);
  });
});
describe('board-resident file workflow',()=>{
  it('should send Start only for the reviewed controller path',()=>{
    const h=harness();
    const channel=h.open();
    h.send(2,{kind:'job_select',path:'/sd/selected.nc'});
    h.data(channel,'File selected\nok\n');
    const mismatch=h.send(3,{kind:'job_start',path:'/sd/reviewed.nc'});
    expect(writes(mismatch)).toEqual([]);
    expect(completions(mismatch)[0]).toMatchObject({
      delivery_state:'not_sent',result:{ok:false,error:{code:'selection_changed'}},
    });
    expect(writes(h.send(4,{kind:'job_start',path:'/sd/selected.nc'}))).toEqual(['M24\n']);
  });
  it('should require a fresh selection after a failed replacement',()=>{
    const h=harness();
    const channel=h.open();
    h.send(2,{kind:'job_select',path:'part one.nc'});
    h.data(channel,'File selected\nok\n');
    expect(writes(h.send(3,{kind:'job_select',path:'missing.nc'}))).toEqual(['M23 missing.nc\n']);
    h.data(channel,'file.open failed: missing.nc\nok\n');
    const start=h.send(4,{kind:'job_start'});
    expect(writes(start)).toEqual([]);
    expect(completions(start)[0]?.result.ok).toBe(false);
  });
  it.each(['v1', 'v2'] as const)('should reject an open report for a different file on %s',(generation)=>{
    const h=harness(config(generation));
    const root=generation==='v1'?'/sd/':'';
    const channel=h.open();
    const selection={kind:'job_select' as const,path:'/sd/parts/requested.nc'};
    expect(writes(h.send(2,selection))).toEqual(['M23 parts/requested.nc\n']);
    expect(completions(h.data(channel,`File opened:${root}parts/other.nc Size:29\nFile selected\nok\n`))[0]?.result)
      .toMatchObject({ok:false,error:{code:'malformed_response'}});
    expect(writes(h.send(3,{kind:'job_start'}))).toEqual([]);
    h.send(4,selection);
    expect(completions(h.data(channel,`File opened:${root}parts/requested.nc Size:29\nFile selected\nok\n`))[0]?.result.ok).toBe(true);
  });
  it.each(['v1','v2'] as const)('checks the opened size before starting a zero-byte position on %s',generation=>{
    for(const total of [29,30]){
      const h=harness(config(generation));
      const channel=h.open();
      const root=generation==='v1'?'/sd/':'';
      h.send(2,{kind:'job_select',path:'/sd/parts/requested.nc'});
      expect(completions(h.data(channel,`File opened:${root}parts/requested.nc Size:29\nFile selected\nok\n`))[0]?.result.ok).toBe(true);
      expect(writes(h.send(3,{kind:'query',query_kind:'job_progress'}))).toEqual(['M27\n']);
      h.data(channel,`SD printing byte 0/${total}\nok\n`);
      expect(writes(h.send(4,{kind:'job_start'}))).toEqual(total===29?['M24\n']:[]);
    }
  });
  it('should separate selection, start, progress, pause, resume and deferred abort',()=>{
    const base=config();
    const h=harness({...base,profile:{...base.profile,capabilities:{...base.profile.capabilities,'query.job_time':true}}});const channel=h.open();
    expect(writes(h.send(2,{kind:'job_select',path:'part one.nc'}))).toEqual(['M23 part one.nc\n']);
    expect(completions(h.data(channel,'File selected\nok\n'))[0]?.result.ok).toBe(true);
    expect(writes(h.send(3,{kind:'job_start'}))).toEqual(['M24\n']);h.data(channel,'ok\n');
    expect(writes(h.send(4,{kind:'query',query_kind:'job_progress'}))).toEqual(['M27\n']);
    expect(h.data(channel,'SD printing byte 20/100\nok\n').find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{job:{state:'starting',progress:{value:20,unit:'byte'}}}});
    h.send(9,{kind:'query',query_kind:'job_time'});
    expect(h.data(channel,'file: /sd/part one.nc, 20 % complete, elapsed time: 00:00:01\nok\n').find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{job:{state:'running'}}});
    expect(writes(h.send(5,{kind:'job_pause'}))).toEqual(['M25\n']);h.data(channel,'ok\n');
    h.send(6,{kind:'query',query_kind:'job_time'});h.data(channel,'SD print is paused at 20/100\nok\n');
    expect(writes(h.send(7,{kind:'job_resume'}))).toEqual(['M24\n']);h.data(channel,'ok\n');
    expect(writes(h.send(8,{kind:'job_cancel'}))).toEqual(['abort\n']);
    expect(h.data(channel,'ok\n').find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{job:{state:'cancelling'}}});
  });
  it('should admit ordered V1 stop even when ordinary queue capacity is one',()=>{
    const base=config('v1');const h=harness({...base,limits:{...base.limits,max_queue_depth:1}});const channel=h.open();
    h.send(2,{kind:'query',query_kind:'temperature'});expect(writes(h.send(3,{kind:'stop'}))).toEqual([]);
    expect(writes(h.data(channel,'T:20 /0\nok\n'))).toEqual(['M112\n']);
    const effects=h.data(channel,'ok Emergency Stop Requested - reset or M999 required to exit HALT state\n');
    expect(effects.some(effect=>effect.kind==='close_transport')).toBe(true);
    expect(completions(effects)[0]?.acknowledged_meaning).toBeDefined();
  });
  it('should map V2 HTTP origin to documented command WebSocket only',()=>{
    const base=config();const h=harness({...base,profile:{...base.profile,transport:{kind:'http',base_url:'https://controller.example/'}}});
    const effects=h.send(2,{kind:'connect'});expect(effects.find(effect=>effect.kind==='open_transport')).toMatchObject({config:{kind:'websocket',url:'wss://controller.example/command'}});
    expect(effects.some(effect=>effect.kind==='http_request')).toBe(false);
  });
});

describe('Smoothieware serial greeting',()=>{
  it('accepts the V2 CDC greeting while establishing a fresh connection',()=>{
    const h=harness(config('v2'));
    const channel=h.open();
    const effects=h.data(channel,'Welcome to Smoothie\nok\n');
    expect(effects.some(effect=>effect.kind==='close_transport')).toBe(false);
  });
  it('keeps the fragmented greeting acknowledgement separate from a pending query',()=>{
    const h=harness(); const channel=h.open();
    expect(writes(h.send(2,{kind:'query',query_kind:'temperature'}))).toEqual(['M105\n']);
    expect(completions(h.data(channel,'Welcome to Smoothie\n')).length).toBe(0);
    expect(completions(h.data(channel,'ok\n')).length).toBe(0);
    expect(completions(h.data(channel,'T:20 /0\nok\n'))[0]?.result.ok).toBe(true);
  });
  it('retires an established session when a greeting arrives during a mutation',()=>{
    const h=harness(); const channel=h.open();
    h.send(2,{kind:'job_select',path:'part.nc'});
    const effects=h.data(channel,'Welcome to Smoothie\nok\n');
    expect(effects.some(effect=>effect.kind==='close_transport')).toBe(true);
    expect(completions(effects)[0]?.delivery_state).toBe('outcome_unknown');
  });
  it('retires an established session when the welcome is repeated',()=>{
    const h=harness(); const channel=h.open(); h.data(channel,'Welcome to Smoothie\nok\n');
    expect(h.data(channel,'Welcome to Smoothie\nok\n').some(effect=>effect.kind==='close_transport')).toBe(true);
  });
  it('does not send a queued command until the greeting acknowledgement arrives',()=>{
    const h=harness(); const channel=h.open(); h.data(channel,'Welcome to Smoothie\n');
    expect(writes(h.send(2,{kind:'query',query_kind:'temperature'}))).toEqual([]);
    expect(writes(h.data(channel,'ok\n'))).toEqual(['M105\n']);
  });
  it('closes the channel on a missing or ambiguous greeting acknowledgement',()=>{
    const h=harness(); const channel=h.open(); h.data(channel,'Welcome to Smoothie\n');
    expect(h.data(channel,'unexpected\n').some(effect=>effect.kind==='close_transport')).toBe(true);
    const h2=harness(); const channel2=h2.open(); h2.data(channel2,'Welcome to Smoothie\n');
    expect(h2.dispatch({kind:'tick',now_ms:101}).some(effect=>effect.kind==='close_transport')).toBe(true);
  });
});

it.each(['v1','v2'] as const)('should retire the file on %s when an alarm clears', generation => {
  for (const state of ['selected','paused','running'] as const) {
    for (const alarm of ['!!','ALARM:2','<Alarm:2|MPos:0,0,0>']) {
      const store = new TelemetryStore(config(generation));
      store.snapshot = {...store.snapshot,job:{state,path:'/sd/part.nc'}};
      store.paused_by_service = state === 'paused';
      expect(store.observe(alarm,'status',12)).toBe(true);
      expect(store.observe('<Idle|MPos:0,0,0>','status',13)).toBe(true);
      expect(store.snapshot.job).toEqual({state:'unknown'});
      expect(store.paused_by_service).toBe(false);
      expect(store.export_snapshot().capabilities['job.playback_disputed']).toBe(true);
    }
  }
});

it('should reject a late selection acknowledgement when an alarm interrupts open', () => {
  const h = harness(config('v2'));
  const channel = h.open();
  const file = {kind:'job_select' as const,path:'/sd/reviewed.nc'};
  expect(writes(h.send(1,file))).toEqual(['M23 reviewed.nc\n']);
  const response = h.data(channel,'File opened:reviewed.nc Size:29\nALARM:2\nFile selected\nok\n');
  expect(completions(response)).toMatchObject([{result:{ok:false,error:{code:'selection_unconfirmed'}}}]);
  expect(writes(h.send(2,file))).toEqual([]);
  expect(writes(h.send(3,{kind:'job_start'}))).toEqual([]);
});

it.each(['job_time','job_progress'] as const)('should withdraw queued Start when %s reports closure', query_kind => {
  const base = config('v2');
  const h = harness({...base,profile:{...base.profile,
    capabilities:{...base.profile.capabilities,'query.job_time':true}}});
  const channel = h.open();
  expect(writes(h.send(1,{kind:'job_select',path:'/sd/reviewed.nc'}))).toEqual(['M23 reviewed.nc\n']);
  const opened = h.data(channel,'File opened:reviewed.nc Size:29\nFile selected\nok\n');
  expect(completions(opened)[0]?.result.ok).toBe(true);
  expect(writes(h.send(2,{kind:'query',query_kind}))).toEqual([query_kind === 'job_time' ? 'progress\n' : 'M27\n']);
  const queued = h.send(3,{kind:'job_start'});
  expect(writes(queued)).toEqual([]);
  expect(completions(queued)).toEqual([]);
  const closed = h.data(channel,'Not currently playing\nok\n');
  expect(writes(closed)).toEqual([]);
  expect(completions(closed)).toMatchObject([
    {key:{request_id:2}, result:{ok:true}},
    {key:{request_id:3}, result:{ok:false}, delivery_state:'not_sent'},
  ]);
  expect(writes(h.send(4,{kind:'job_start'}))).toEqual([]);
});

it.each(['job_time','job_progress'])('should reject a closed V2 file when %s reports idle', kind => {
  const store = new TelemetryStore(config('v2'));
  store.snapshot = {...store.snapshot,job:{state:'selected',path:'/sd/part.nc'}};
  store.observe('SD printing byte 0/100','job_progress',8);
  store.observe('SD print is paused at 0/100','job_time',9);
  expect(store.snapshot.job).toMatchObject({state:'selected',path:'/sd/part.nc'});
  expect(store.observe('Not currently playing',kind,10)).toBe(true);
  expect(store.snapshot.job).toEqual({state:'unknown'});
  expect(store.query_result('job_progress')).toMatchObject({idle_observed_at:null});
  expect(store.export_snapshot().capabilities['job.playback_disputed']).toBe(true);
  store.observe('Not currently playing','job_progress',11);
  expect(store.query_result('job_progress')).toMatchObject({idle_observed_at:11});
});

it.each(['v1', 'v2'] as const)('keeps Pause pending across byte progress on %s', generation => {
  for (const acknowledged of [false, true]) {
    const store = new TelemetryStore(config(generation));
    store.snapshot = {...store.snapshot, job:{state:'pause_requested',path:'/sd/part.nc'}};
    store.paused_by_service = acknowledged;
    expect(store.observe('SD printing byte 25/100','job_progress',10)).toBe(true);
    expect(store.snapshot.job).toMatchObject({state:'pause_requested',path:'/sd/part.nc',progress:{value:25}});
    for (const kind of ['job_time','job_progress']) {
      const stopped = store.copy();
      expect(stopped.observe('Not currently playing',kind,11)).toBe(true);
      expect(stopped.export_snapshot().job).toEqual({state:'unknown'});
      expect(stopped.query_result('job_progress')).toMatchObject({idle_observed_at:null});
      expect(stopped.paused_by_service).toBe(false);
      expect(stopped.export_snapshot().capabilities['job.playback_disputed']).toBe(true);
      stopped.observe('Not currently playing','job_progress',12);
      expect(stopped.export_snapshot().capabilities['job.playback_disputed']).toBeUndefined();
    }
    const confirmed = store.copy();
    expect(confirmed.observe('SD print is paused at 26/100','job_time',11)).toBe(true);
    expect(confirmed.snapshot.job.state).toBe('paused');
    expect(confirmed.snapshot.job.path).toBe(acknowledged ? '/sd/part.nc' : undefined);
    for (const bytes of ['101/100','0/0','-1/100','1/9007199254740992']) {
      expect(store.observe('SD print is paused at '+bytes,'job_time',11)).toBe(false);
      expect(store.snapshot.job.state).toBe('pause_requested');
    }
    for (const [current,total] of [[4,100],[26,101]] as const) {
      const paused = store.copy();
      expect(paused.observe(`SD print is paused at ${current}/${total}`,'job_time',11)).toBe(true);
      expect(paused.snapshot.job.path).toBeUndefined();
      expect(serialize(config(generation),{kind:'job_resume'},paused.export_snapshot()).ok).toBe(false);
      const conflict = store.copy();
      conflict.observe(`SD printing byte ${current}/${total}`,'job_progress',11);
      const observed = conflict.export_snapshot().job;
      expect(observed).toMatchObject({state:'unknown',progress:{value:current},total:{value:total}});
      expect(observed.path).toBeUndefined();
      expect(conflict.paused_by_service).toBe(false);
      expect(conflict.playback_revision).toBe(store.playback_revision + 1);
    }
    if (generation === 'v2') {
      store.observe('file: /sd/part.nc, 25 % complete, elapsed time: 00:01:00','job_time',11);
      expect(store.snapshot.job.state).toBe('pause_requested');
      expect(store.paused_by_service).toBe(acknowledged);
      store.observe('file: /sd/other.nc, 3 % complete, elapsed time: 00:00:03','job_time',12);
      const observed = store.export_snapshot().job;
      expect(observed.path).toBeUndefined();
      expect(observed.progress).toBeUndefined();
      expect(observed.total).toBeUndefined();
      expect(observed.percent?.value).toBe(3);
    }
  }
});

it.each(['v1','v2'] as const)('keeps Stop available with every ordinary %s slot occupied',generation=>{
  const h=harness(config(generation));
  const channel=h.open();
  for(const id of [2,3,4,5]) expect(completions(h.send(id,{kind:'query',query_kind:'temperature'}))).toEqual([]);
  expect(completions(h.send(6,{kind:'query',query_kind:'temperature'}))[0]?.result).toMatchObject({ok:false,error:{code:'queue_full'}});
  const stopped=h.send(7,{kind:'stop'});
  for(const id of [3,4,5]){
    const replies=completions(stopped).filter(reply=>reply.key.request_id===id);
    expect(replies).toHaveLength(1);
    expect(replies[0]).toMatchObject({delivery_state:'not_sent',result:{ok:false,error:{code:'canceled'}}});
  }
  if(generation==='v1'){
    expect(writes(stopped)).toEqual([]);
    expect(writes(h.data(channel,'T:20 /0\nok\n'))).toEqual(['M112\n']);
  }else expect(writes(stopped)).toEqual(['\x18']);
});

describe('touch probe observations', () => {
  for (const generation of ['v1','v2'] as const) {
    it('should withhold unacknowledged or contradictory probe contact on '+generation, () => {
      const h = harness(config(generation));
      const channel = h.open();
      const prefix = generation === 'v2' ? '(Probe)PB10!^:' : 'Probe: ';
      /** Begin a separate endstop query with no evidence from the prior reply. */
      const query = (id: number): void => {
        expect(writes(h.send(id,{kind:'query',query_kind:'endstops'},id))).toEqual(['M119\n']);
      };
      /** Require a snapshot even when the previous input was invalidated. */
      const report = (line: string, at: number): string | undefined => {
        const change = h.data(channel,line,at).find(effect => effect.kind === 'snapshot_changed');
        if (!change) throw new Error('Missing probe snapshot');
        return change.snapshot.probe;
      };
      query(2);
      expect(report(prefix+'1\n',3)).toBeUndefined();
      expect(report('ok\n',4)).toBe('triggered');
      query(5);
      expect(report(prefix+'0\n',6)).toBeUndefined();
      expect(report('error: rejected\nok\n',7)).toBeUndefined();
      query(8);
      expect(report(prefix+'1\n'+prefix+'0\nok\n',9)).toBeUndefined();
      query(10);
      expect(report('ok '+prefix+'0\n',11)).toBe('open');
      query(12);
      expect(report(prefix+'0X\nok\n',13)).toBeUndefined();
      query(14);
      expect(report(prefix+'1\n',15)).toBeUndefined();
      expect(report('ok\n',115)).toBe('unknown');
    });
    it('should expire the reported pin state on '+generation, () => {
      const store = new TelemetryStore(config(generation));
      const v2 = generation === 'v2';
      store.observe(v2 ? 'X_min:1 (Probe)PB10!^:0 ' : 'X_min:1 Probe: 0','endstops',10);
      expect(store.export_snapshot().probe).toBe('open');
      store.observe(v2 ? '(Probe)PB10!^:1' : ' Probe: 1','endstops',20);
      expect(store.export_snapshot().probe).toBe('triggered');
      store.stale(120);
      expect(store.export_snapshot().probe).toBe('unknown');
      expect(store.observe(v2 ? '(Probe)PB10' : 'Probe: 2','endstops',130)).toBe(false);
    });
  }
});

describe('probing command ownership', () => {
  const hit = '[PRB:159.000,105.000,-45.000:1]';
  it('should require one successful contact in the current search', () => {
    for (const lines of [[],[hit,hit],[hit,'ALARM: Probe fail'],['[PRB:1,2,3:0]'],['[PRB:1,x,3:1]'],[hit]]) {
      const response = new ResponseAssembler('probe_search');
      for (const line of lines) response.accept(line,'v2',false);
      const result = response.accept('ok','v2',false).result;
      if (lines.length === 1 && lines[0] === hit) expect(result).toEqual({ok:true,value:{contact:[159,105,-45]}});
      else expect(result?.ok).toBe(false);
    }
  });
  it('should require one explicit sample and reject an ambiguous miss', () => {
    const miss = '[PRB:159,105,-48:0]';
    for (const lines of [[],[hit,miss],[miss,hit],[miss,'ALARM: Probe fail'],[miss]]) {
      const response = new ResponseAssembler('probe_sample');
      for (const line of lines) response.accept(line,'v2',false);
      const result = response.accept('ok','v2',false).result;
      if (lines.length === 1) expect(result).toEqual({ok:true,value:{clear:[159,105,-48]}});
      else expect(result?.ok).toBe(false);
    }
  });
  it('should ignore the historical contact in a work offset dump', () => {
    const response = new ResponseAssembler('work_systems');
    for (const system of [54,55,56,57,58,59]) response.accept('[G'+system+':160,100,-40]','v2',false);
    response.accept(hit,'v2',false);
    const result = response.accept('ok','v2',false).result;
    expect(result).toMatchObject({ok:true,value:{G54:[160,100,-40]}});
    if (result?.ok) expect(result.value).not.toHaveProperty('contact');
  });
});

describe('controller program changes',()=>{
  const base=config();
  const profile={...base.profile,capabilities:{...base.profile.capabilities,'job.move':true,'job.delete':true,'job.list':true}};
  const path='/sd/part one.nc';
  const snapshot={...new TelemetryStore(base).snapshot,timestamp:100,machine_state:'Idle',job_listing:{entries:[{path,kind:'unknown' as const,selectable:true}],complete:true}};
  it('should quote one listed program and reject unsafe or stale moves',()=>{
    const move=(target:string)=>serialize({...base,profile},{kind:'job_move',path,target},snapshot);
    expect(move('/sd/Done/test.nc')).toMatchObject({ok:true,value:[{text:'mv "/sd/part one.nc" "/sd/Done/test.nc"\n'}]});
    for(const target of [path,'/sd/PART ONE.nc','/sd/../file.nc','/sd/a" b.nc','/sd/config','/sd/a.nc\n'])expect(move(target).ok).toBe(false);
    for(const source of ['/sd/gone.nc','/sd','/sd/part one.nc"'])expect(serialize({...base,profile},{kind:'job_delete',path:source},snapshot).ok).toBe(false);
    expect(serialize({...base,profile},{kind:'job_delete',path},{...snapshot,machine_state:'Run'}).ok).toBe(false);
    expect(serialize(base,{kind:'job_delete',path},snapshot).ok).toBe(false);
  });
  it('should match the deleted path and retain rename failures through ok',()=>{
    const remove=(reply:string)=>new ResponseAssembler('job_delete',1024,8,'rm "/sd/part one.nc"').accept(reply,'v2',false).result?.ok;
    expect(remove('deleted '+path)).toBe(true);
    for(const reply of ['deleted /sd/other.nc','ok','Could not delete '+path])expect(remove(reply)).toBe(false);
    const move=new ResponseAssembler('job_move');
    expect(move.accept('Could not rename a to b','v2',false).terminal).toBe(false);
    expect(move.accept('ok','v2',false).result?.ok).toBe(false);
  });
});

it('retires the selected path and transferred bytes when elapsed time reverses on the same file', () => {
  const store = new TelemetryStore(config('v2'));
  store.update({job:{state:'running',path:'/sd/part.nc'}});
  store.observe('SD printing byte 25/100','job_progress',10);
  const report = 'file: /sd/part.nc, 25 % complete, elapsed time: 00:01:00';
  store.observe(report,'job_time',11);
  const same = store.copy();
  same.observe(report,'job_time',12);
  expect(same.export_snapshot().job).toMatchObject({state:'running',path:'/sd/part.nc',progress:{value:25}});
  const revision = same.playback_revision;
  same.observe('file: /sd/part.nc, 3 % complete, elapsed time: 00:00:03','job_time',13);
  expect(same.playback_revision).toBe(revision+1);
  expect(same.copy().playback_revision).toBe(same.playback_revision);
  const job = same.export_snapshot().job;
  expect(job).toMatchObject({state:'unknown',reported_name:'/sd/part.nc',percent:{value:3}});
  expect(job.path).toBeUndefined();
  expect(job.progress).toBeUndefined();
  expect(job.total).toBeUndefined();
  same.observe('File selected','status',14);
  expect(same.export_snapshot().job).toEqual({state:'unknown'});
});

it('expires queued playback authority independently of fresh temperatures and keeps Stop available', () => {
  const base=config('v2');
  const h=harness({...base,profile:{...base.profile,capabilities:{...base.profile.capabilities,'query.job_time':true}}});
  const channel=h.open();
  h.send(1,{kind:'query',query_kind:'job_time'});
  h.data(channel,'file: /sd/test.nc, 40 % complete, elapsed time: 00:01:30\nok\n');
  h.send(2,{kind:'query',query_kind:'temperature'},90);
  expect(completions(h.send(3,{kind:'job_pause'},100))).toEqual([]);
  const expired=h.data(channel,'T:20 /0\nok\n',101);
  expect(writes(expired)).toEqual([]);
  expect(completions(expired).find(item=>item.key.request_id===3)).toMatchObject({
    delivery_state:'not_sent',result:{ok:false,error:{code:'selection_changed'}},
  });
  expect(writes(h.send(4,{kind:'job_select',path:'/sd/test.nc'},102))).toEqual([]);
  expect(writes(h.send(5,{kind:'stop'},103))).toEqual(['\x18']);
});

it('refuses queued Pause after a timer reversal even if the filename is unchanged', () => {
  const base=config('v2');
  const h=harness({...base,profile:{...base.profile,capabilities:{...base.profile.capabilities,'query.job_time':true}}});
  const channel=h.open();
  h.send(1,{kind:'query',query_kind:'job_time'});
  h.data(channel,'file: /sd/replay.nc, 80 % complete, elapsed time: 00:05:00\nok\n');
  h.send(2,{kind:'query',query_kind:'job_time'});
  expect(completions(h.send(3,{kind:'job_pause'}))).toEqual([]);
  const changed=h.data(channel,'file: /sd/replay.nc, 1 % complete, elapsed time: 00:00:02\nok\n');
  expect(writes(changed)).toEqual([]);
  expect(completions(changed)).toContainEqual(expect.objectContaining({
   key:{session_id:1,request_id:3},delivery_state:'not_sent',
   result:expect.objectContaining({ok:false,error:expect.objectContaining({code:'selection_changed'})}),
  }));
});

it('expires Start when only an acknowledgement and byte position arrive',()=>{
  const base=config('v2');
  const h=harness({...base,profile:{...base.profile,capabilities:{...base.profile.capabilities,'query.job_time':true}}});
  const link=h.open();
  const selection={kind:'job_select' as const,path:'/sd/parts/requested.nc'};
  h.send(2,selection);
  h.data(link,'File selected\nok\n');
  expect(writes(h.send(3,{kind:'job_start'}))).toEqual(['M24\n']);
  h.data(link,'ok\n',2);
  h.send(4,{kind:'query',query_kind:'job_progress'},90);
  h.data(link,'SD printing byte 1/29\nok\n',91);
  const expired=h.dispatch({kind:'tick',now_ms:101}).find(effect=>effect.kind==='snapshot_changed')?.snapshot;
  expect(expired?.job.state).toBe('unknown');
  expect(expired?.job.path).toBeUndefined();
  expect(expired?.capabilities['job.playback_disputed']).toBe(true);
  expect(writes(h.send(5,selection,102))).toEqual([]);
});
