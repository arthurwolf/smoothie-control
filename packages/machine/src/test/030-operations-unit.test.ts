import {describe,expect,it} from 'bun:test';
import {TelemetryStore} from '../telemetry_store';
import {serialize} from '../protocol/gcode_serializer';
import {config,harness,writes,completions} from './harness';

/** Fixtures represent protocol bytes only, never live or product telemetry. */
describe('machine diversity and field freshness',()=>{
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
  it('should scale configured Switch output without inventing readback',()=>{
    const base=config();const c={...base,profile:{...base.profile,capabilities:{...base.profile.capabilities,set_output:true},units:{...base.profile.units,laser:'normalized'},output_map:[{id:'laser',kind:'spindle' as const,unit:'normalized',min:0,max:1,write:{on_code:'M3',off_code:'M5',parameter:'S' as const}}]}};
    const store=new TelemetryStore(c);
    expect(serialize(c,{kind:'set_output',output_id:'laser',unit:'normalized',value:0.25},store.export_snapshot())).toMatchObject({ok:true,value:[{text:'M3 S25\n'}]});
    expect(store.export_snapshot().outputs.laser).toMatchObject({value:null,validity:'unknown'});
    expect(serialize(c,{kind:'set_output',output_id:'laser',unit:'normalized',value:2},store.export_snapshot()).ok).toBe(false);
  });
});
describe('board-resident file workflow',()=>{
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
  it('should reject an open report for a different file',()=>{
    const h=harness();
    const channel=h.open();
    const selection={kind:'job_select' as const,path:'/sd/parts/requested.nc'};
    expect(writes(h.send(2,selection))).toEqual(['M23 parts/requested.nc\n']);
    expect(completions(h.data(channel,'File opened:parts/other.nc Size:29\nFile selected\nok\n'))[0]?.result)
      .toMatchObject({ok:false,error:{code:'malformed_response'}});
    expect(writes(h.send(3,{kind:'job_start'}))).toEqual([]);
    h.send(4,selection);
    expect(completions(h.data(channel,'File opened:parts/requested.nc Size:29\nFile selected\nok\n'))[0]?.result.ok).toBe(true);
  });
  it('should separate selection, start, progress, pause, resume and deferred abort',()=>{
    const h=harness();const channel=h.open();
    expect(writes(h.send(2,{kind:'job_select',path:'part one.nc'}))).toEqual(['M23 part one.nc\n']);
    expect(completions(h.data(channel,'File selected\nok\n'))[0]?.result.ok).toBe(true);
    expect(writes(h.send(3,{kind:'job_start'}))).toEqual(['M24\n']);h.data(channel,'ok\n');
    expect(writes(h.send(4,{kind:'query',query_kind:'job_progress'}))).toEqual(['M27\n']);
    expect(h.data(channel,'SD printing byte 20/100\nok\n').find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{job:{state:'running',progress:{value:20,unit:'byte'}}}});
    expect(writes(h.send(5,{kind:'job_pause'}))).toEqual(['M25\n']);h.data(channel,'ok\n');
    h.send(6,{kind:'query',query_kind:'job_progress'});h.data(channel,'SD printing byte 20/100\nok\n');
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
