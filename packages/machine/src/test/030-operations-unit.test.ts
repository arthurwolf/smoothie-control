import {describe,expect,it} from 'bun:test';
import {TelemetryStore} from '../telemetry_store';
import {serialize} from '../protocol/gcode_serializer';
import {ResponseAssembler} from '../protocol/response_assembler';
import {config,harness,writes,completions} from './harness';

describe('firmware identity evidence', () => {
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

it('rejects a reviewed cancellation when controller playback changes before handoff', () => {
  const base = config();
  const h = harness({...base, profile:{...base.profile, capabilities:{...base.profile.capabilities, 'query.job_time':true}}});
  const channel = h.open();
  expect(writes(h.send(5, {kind:'job_select', path:'/sd/reviewed.nc'}))).toEqual(['M23 reviewed.nc\n']);
  h.data(channel, 'File selected\nok\n');
  h.send(1, {kind:'query', query_kind:'job_time'});
  h.data(channel, 'file: /sd/reviewed.nc, 20 % complete, elapsed time: 00:00:01\nok\n');
  expect(writes(h.send(2, {kind:'query', query_kind:'job_time'}))).not.toEqual([]);
  expect(writes(h.send(3, {kind:'job_cancel', path:'/sd/reviewed.nc'}))).toEqual([]);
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
      store.observe('<Run|WPos:11>', 'status', 4);
      expect(work()?.y).toBeUndefined();
      store.observe('<Run|WPos:11,20|WPos:12,21>', 'status', 5);
      expect(work()).toEqual({});
      store.observe('<Idle|WPos:15,25,0>', 'status', 6);
      expect(store.copy().export_snapshot().status_work_axes?.y)
        .toMatchObject({value:25, observed_at:6, unit:'mm', validity:'known'});
      store.stale(7, true);
      expect(work()).toEqual({});
      store.observe('[GC:G21]', 'modal_state', 8);
      store.observe('<Idle|WPos:15,25,0>', 'status', 9);
      store.invalidate_motion();
      expect(work()).toEqual({});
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
    expect(store.export_snapshot().work_offset).toMatchObject({value:2,unit:'index',observed_at:1});
    store.observe('[GC:G54 G55 G21]', 'modal_state', 2);
    expect(store.export_snapshot().work_offset).toBeUndefined();
    store.observe('[GC:G59 G21]', 'modal_state', 3);
    expect(store.export_snapshot().work_offset?.value).toBe(6);
    store.observe('[GC:G21]', 'modal_state', 4);
    expect(store.export_snapshot().work_offset).toBeUndefined();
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
  it('should emit relative mm jog without changing modal positioning',()=>{
    const c=config();const store=new TelemetryStore(c);store.observe('[GC:G21]','modal_state',1);store.observe('Idle|WPos:10,0,0','status',1);
    expect(serialize(c,{kind:'jog',axis:'linear',delta:-2,feed_rate:120},store.export_snapshot())).toMatchObject({ok:true,value:[{text:'$J -r X-2 F120\n'}]});
    expect(serialize(c,{kind:'jog',axis:'rotary',delta:2,feed_rate:120},store.export_snapshot()).ok).toBe(false);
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
    ['same origin','<Idle|WPos:13,23,0|MPos:23,43,0>',['$J -r X12 Y7 F120\n'],120,'busy'],
    ['feed rounded within limit','<Idle|WPos:13,23,0|MPos:23,43,0>',['$J -r X12 Y7 F120\n'],120.0000004,'busy'],
    ['feed rounded above limit','<Idle|WPos:13,23,0|MPos:23,43,0>',[],120.0000008,'out_of_range'],
    ['changed origin','<Idle|WPos:13,23,0|MPos:24,43,0>',[],120,'busy'],
    ['missing machine position','<Idle|WPos:13,23,0>',[],120,'busy'],
    ['active motion','<Run|WPos:13,23,0|MPos:23,43,0>',[],120,'busy'],
  ] as const)('should use the final paired position with %s', (_case, status, expected, feed_rate, error) => {
    const base = config('v1');
    const h = harness({...base, profile:{...base.profile, firmware_version:'fixture-build',
      axis_map:{x:'X',y:'Y'}, units:{x:'mm',y:'mm'},
      axis_limits:{x:{min:0,max:50},y:{min:0,max:50,max_feed_rate:120.0000008}},
      capabilities:{...base.profile.capabilities,'query.firmware_identity':true,move_absolute_xy:true}}});
    const channel = h.open();
    const target = {x:25,y:30,origin_x:10,origin_y:20,session_id:channel.session_id,work_offset:1};
    const intent = {kind:'move_absolute_xy',absolute_target:target,feed_rate} as const;
    expect(completions(h.send(2,intent))[0]?.result).toMatchObject({ok:false,error:{code:'firmware_identity_mismatch'}});
    h.send(3,{kind:'query',query_kind:'firmware_identity'},2);
    h.data(channel,'FIRMWARE_NAME:Smoothieware, FIRMWARE_VERSION:fixture-build\nok\n',3);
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
