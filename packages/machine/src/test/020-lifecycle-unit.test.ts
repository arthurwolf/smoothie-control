import {describe,expect,it} from 'bun:test';
import type {MachineEvent} from '@smoothie-control/contracts';
import {create_machine_service} from '../service';
import {config,harness,request,writes,completions} from './harness';

describe('public service authority and correlation',()=>{
  it('should reject host-denied requests without opening or writing',()=>{
    const configuration=config();const h=harness({...configuration,authorization_port:{authorize:()=>({ok:true,value:{allowed:false}})}});
    const effects=h.send(1,{kind:'connect'});expect(effects.some(effect=>effect.kind==='open_transport')).toBe(false);
    expect(completions(effects)[0]?.result).toMatchObject({ok:false,error:{code:'permission_denied'}});
  });
  it('should avoid channel collision with its connect parent',()=>{
    const h=harness(); const effects=h.send(1,{kind:'connect'});const open=effects.find(effect=>effect.kind==='open_transport');
    expect(open?.key).not.toEqual({session_id:1,request_id:1});
    if(!open||open.kind!=='open_transport')throw new Error('missing open');
    expect(completions(h.dispatch({kind:'transport_opened',key:open.key,now_ms:1}))[0]?.key).toEqual({session_id:1,request_id:1});
  });
  it('should keep intent alone from authorizing a mutation',()=>{
    const h=harness();h.open();const req=request(2,{kind:'console_command',text:'version'});
    const effects=h.dispatch({kind:'request',request:{...req,grant_ref:{session_id:2,token:'mismatch'}},now_ms:1});
    expect(writes(effects)).toEqual([]);expect(completions(effects)[0]?.delivery_state).toBe('not_sent');
  });
  it('should distinguish a refused connection from an interrupted command',()=>{
    const h=harness();
    const open=h.send(1,{kind:'connect'}).find(effect=>effect.kind==='open_transport');
    if(!open||open.kind!=='open_transport')throw new Error('missing open');
    const effects=h.dispatch({kind:'transport_error',key:open.key,now_ms:1,delivery_state:'not_sent',
      error:{code:'adapter',message:'Untrusted adapter text',retryable:true}});
    const error={code:'transport_error',message:'Could not open the controller connection. No commands were sent.'};
    expect(completions(effects)).toMatchObject([{delivery_state:'not_sent',result:{ok:false,error}}]);
    expect(effects).toContainEqual({kind:'close_transport',key:open.key});
    expect(effects.find(effect=>effect.kind==='diagnostic')).toMatchObject({error});
    expect(writes(effects)).toEqual([]);
  });
  it('should recheck revoked authority before handing off a queued mutation',()=>{
    let allowed=true;const h=harness({...config(),authorization_port:{authorize:()=>({ok:true,value:{allowed}})}});const channel=h.open();
    expect(writes(h.send(2,{kind:'query',query_kind:'temperature'}))).toEqual(['M105\n']);
    expect(writes(h.send(3,{kind:'console_command',text:'version'}))).toEqual([]);allowed=false;
    const effects=h.data(channel,'T:20 /0\nok\n');expect(writes(effects)).toEqual([]);
    expect(completions(effects).find(effect=>effect.key.request_id===3)?.result).toMatchObject({ok:false,error:{code:'permission_denied'}});
  });
});
describe('cancellation, uncertainty and retirement',()=>{
  it('should retain response ownership after active cancellation',()=>{
    const h=harness();const channel=h.open();h.send(2,{kind:'query',query_kind:'temperature'});h.send(3,{kind:'query',query_kind:'endstops'});
    const cancelled=h.dispatch({kind:'cancel_request',key:request(2,{kind:'stop'}).key,now_ms:1});
    expect(completions(cancelled)[0]?.delivery_state).toBe('outcome_unknown');expect(writes(cancelled)).toEqual([]);
    const released=h.data(channel,'T:20 /0\nok\n');expect(writes(released)).toEqual(['M119\n']);
    expect(completions(released).some(effect=>effect.key.request_id===2)).toBe(false);
  });
  it('should cancel queued work as not sent',()=>{
    const h=harness();const channel=h.open();h.send(2,{kind:'query',query_kind:'temperature'});h.send(3,{kind:'console_command',text:'version'});
    const effects=h.dispatch({kind:'cancel_request',key:request(3,{kind:'stop'}).key,now_ms:1});
    expect(completions(effects)[0]?.delivery_state).toBe('not_sent');expect(writes(h.data(channel,'T:20 /0\nok\n'))).toEqual([]);
  });
  it('should not replay an uncertain mutation after reconnect',()=>{
    const h=harness();const channel=h.open();h.send(2,{kind:'console_command',text:'version'});
    const effects=h.dispatch({kind:'transport_closed',key:channel,now_ms:2});
    expect(completions(effects)[0]?.delivery_state).toBe('outcome_unknown');
    const reconnect=h.send(3,{kind:'connect'},3);expect(writes(reconnect)).toEqual([]);
    const open=reconnect.find(effect=>effect.kind==='open_transport');if(!open||open.kind!=='open_transport')throw new Error('missing reconnect');
    expect(writes(h.dispatch({kind:'transport_opened',key:open.key,now_ms:3}))).toEqual([]);
  });
  it('should require firmware identity from the new transport after reconnect', () => {
    const base = config('v1');
    const h = harness({...base, profile:{...base.profile, firmware_version:'initial-build',
      capabilities:{...base.profile.capabilities,'query.firmware_identity':true,move_absolute_xy:true}}});
    const old = h.open();
    const identity = {kind:'query', query_kind:'firmware_identity'} as const;
    const report = (build:string) => `FIRMWARE_NAME:Smoothieware, FIRMWARE_VERSION:${build}\n`;
    const capabilities = (id:number, now:number) =>
      completions(h.send(id,{kind:'query',query_kind:'capabilities'},now))[0]?.result;
    expect(capabilities(10,1)).toMatchObject({ok:true,value:{firmware_version:'initial-build',reported_firmware_version:null}});
    expect(writes(h.send(11,identity))).toEqual(['M115\n']);
    expect(h.data(old,report('initial-build')+'ok\n').find(effect=>effect.kind==='snapshot_changed'))
      .toMatchObject({snapshot:{capabilities:{move_absolute_xy:true}}});
    expect(capabilities(12,1)).toMatchObject({ok:true,value:{reported_firmware_version:'initial-build'}});
    expect(writes(h.send(2,identity))).toEqual(['M115\n']);
    expect(completions(h.data(old,report('old-build')))).toEqual([]);
    const closed = h.dispatch({kind:'transport_closed',key:old,now_ms:2});
    expect(completions(closed)[0]?.result).toMatchObject({ok:false});
    expect(closed.find(effect=>effect.kind==='snapshot_changed'))
      .toMatchObject({snapshot:{capabilities:{move_absolute_xy:false}}});
    expect(capabilities(13,2)).toMatchObject({ok:true,value:{reported_firmware_version:null}});

    const open = h.send(3,{kind:'connect'},3).find(effect=>effect.kind==='open_transport');
    if (!open) throw new Error('Expected reconnect transport');
    expect(open.key.session_id).not.toBe(old.session_id);
    expect(h.dispatch({kind:'transport_opened',key:open.key,now_ms:3}).find(effect=>effect.kind==='snapshot_changed'))
      .toMatchObject({snapshot:{capabilities:{move_absolute_xy:false}}});
    expect(capabilities(14,3)).toMatchObject({ok:true,value:{reported_firmware_version:null}});
    expect(writes(h.send(4,identity,4))).toEqual(['M115\n']);
    expect(h.data(old,report('old-build')+'ok\n',5)).toEqual([
      expect.objectContaining({kind:'diagnostic',error:expect.objectContaining({code:'stale_callback'})}),
    ]);
    const replied = h.data(open.key,report('new-build')+'ok\n',6);
    expect(completions(replied)[0]?.result)
      .toEqual({ok:true,value:{generation:'v1',firmware_version:'new-build'}});
    expect(replied.find(effect=>effect.kind==='snapshot_changed'))
      .toMatchObject({snapshot:{capabilities:{move_absolute_xy:false}}});
    expect(capabilities(15,6)).toMatchObject({ok:true,value:{reported_firmware_version:'new-build'}});
  });
  it.each(['v1','v2'] as const)('should retire rejected privileged console in %s',generation=>{
    const h=harness(config(generation));const channel=h.open();h.send(2,{kind:'console_command',text:'version'});h.send(3,{kind:'query',query_kind:'temperature'});
    const effects=h.data(channel,generation==='v1'?'error: bad argument\nok\n':'error:Invalid statement\n');
    expect(effects.some(effect=>effect.kind==='close_transport')).toBe(true);expect(writes(effects)).toEqual([]);
    expect(completions(effects).map(effect=>effect.key.request_id).sort()).toEqual([2,3]);
  });
  it('should drop all retired callbacks without advancing time or current ownership',()=>{
    const h=harness();h.open();h.send(2,{kind:'query',query_kind:'temperature'});
    const key={session_id:99,request_id:99};
    const events:MachineEvent[]=[{kind:'transport_opened',key,now_ms:1000},{kind:'transport_closed',key,now_ms:1000},{kind:'transport_data',key,bytes:new TextEncoder().encode('ok\n'),now_ms:1000},{kind:'transport_write_completed',key,accepted_bytes:1,delivery_state:'acknowledged',now_ms:1000},{kind:'transport_response',key,response:{status:200,headers:{},body:new Uint8Array(),delivery_state:'acknowledged'},now_ms:1000},{kind:'transport_error',key,error:{code:'test',message:'test',retryable:false},delivery_state:'outcome_unknown',now_ms:1000}];
    for(const event of events){const effects=h.dispatch(event);expect(effects).toHaveLength(1);expect(effects[0]?.kind).toBe('diagnostic');}
    expect(h.service.dispatch({kind:'tick',now_ms:2}).ok).toBe(true);
  });
  it('should mark exact V2 halt telemetry as alarm',()=>{
    const h=harness();const channel=h.open();const effects=h.data(channel,'Entering Alarm/Halt state\n');
    expect(effects.find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{machine_state:'Alarm',alarms:[{message:'Entering Alarm/Halt state'}]}});
    const reason=h.data(channel,'ALARM: Hard limit\n');
    expect(reason.find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{machine_state:'Alarm',alarms:[{message:'Entering Alarm/Halt state'},{message:'ALARM: Hard limit'}]}});
    expect(writes(h.send(2,{kind:'query',query_kind:'status'}))).toEqual(['$G\n']);
    expect(writes(h.data(channel,'[GC:G21]\nok\n'))).toEqual(['get status\n']);
    const recovered=h.data(channel,'Idle|WPos:1,0,0\nok\n');
    expect(recovered.find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{machine_state:'Idle',alarms:[]}});
    expect(writes(h.send(3,{kind:'query',query_kind:'status'}))).toEqual(['$G\n']);
    expect(writes(h.data(channel,'[GC:G21]\nok\n'))).toEqual(['get status\n']);
    const later=h.data(channel,'Alarm:1\nok\n');
    expect(later.find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{machine_state:'Alarm:1',alarms:[]}});
  });
  it('acknowledges typed unlock without retiring the channel or inventing Idle',()=>{
    const h=harness();const channel=h.open();h.data(channel,'ALARM: Hard limit\n');
    expect(writes(h.send(2,{kind:'unlock'}))).toEqual(['M999\n']);
    const reply=h.data(channel,'ok\n');
    expect(completions(reply)[0]?.result.ok).toBe(true);
    expect(reply.some(effect=>effect.kind==='close_transport')).toBe(false);
    expect(writes(h.send(3,{kind:'query',query_kind:'status'}))).toEqual(['$G\n']);
    expect(writes(h.data(channel,'[GC:G21]\nok\n'))).toEqual(['get status\n']);
    const idle=h.data(channel,'Idle\nok\n');
    expect(idle.find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{machine_state:'Idle',alarms:[]}});
  });
  it('keeps a filename prefix off the wire and clears it on a fresh directory read',()=>{
    const h=harness();const channel=h.open();
    expect(writes(h.send(2,{kind:'job_list',path:'/sd',prefix:'part 170'}))).toEqual(['ls /sd\n']);
    const rows='----A 2026/12/17 02:35      6299  part 1.nc\n----A 2026/12/17 02:35      6299  part 170.nc\n   2 File(s),     12598 bytes total\n   0 Dir(s),   202400 bytes free\n';
    const filtered=h.data(channel,rows).find(effect=>effect.kind==='snapshot_changed');
    expect(filtered?.snapshot.job_listing).toMatchObject({prefix:'part 170',complete:true,entries:[{path:'/sd/part 170.nc'}]});
    expect(writes(h.send(3,{kind:'job_list',path:'/sd'}))).toEqual(['ls /sd\n']);
    const refreshed=h.data(channel,rows).find(effect=>effect.kind==='snapshot_changed');
    expect(refreshed?.snapshot.job_listing?.prefix).toBeUndefined();
    expect(refreshed?.snapshot.job_listing?.entries).toHaveLength(2);
    expect(writes(h.send(4,{kind:'job_list',path:'/sd',prefix:'bad/name'}))).toEqual([]);
  });
  it('recognizes bare alarms during metadata-prefixed directory listings',()=>{
    const h=harness();const channel=h.open();
    expect(writes(h.send(2,{kind:'job_list',path:'/sd/Programs'}))).toEqual(['ls /sd/Programs\n']);
    const effects=h.data(channel,'ALARM: Hard limit\n');
    expect(effects.find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{machine_state:'Alarm',alarms:[{message:'ALARM: Hard limit'}]}});
  });
  it('should retire malformed framing without writing queued work',()=>{
    const h=harness();const channel=h.open();h.send(2,{kind:'query',query_kind:'temperature'});h.send(3,{kind:'console_command',text:'version'});
    const effects=h.dispatch({kind:'transport_data',key:channel,bytes:new Uint8Array([255,10]),now_ms:2});
    expect(writes(effects)).toEqual([]);expect(effects.some(effect=>effect.kind==='close_transport')).toBe(true);
    expect(completions(effects)).toHaveLength(2);
  });
  it('should make disposal idempotent and reject later commands',()=>{
    const h=harness();h.service.dispose();h.service.dispose();expect(h.service.dispatch({kind:'tick',now_ms:1})).toMatchObject({ok:false,error:{code:'disposed'}});
  });
});
it('should reject effect capacity smaller than the terminal reservation',()=>{
  const configuration=config();expect(create_machine_service({...configuration,limits:{...configuration.limits,max_effects:4}}).ok).toBe(false);
});

it('should preempt an active V2 command with one control-X halt and retire after its exact report',()=>{
  const h=harness();const channel=h.open();h.send(2,{kind:'query',query_kind:'temperature'});
  const effects=h.send(3,{kind:'stop'});expect(writes(effects)).toEqual(['\x18']);
  expect(completions(effects)[0]).toMatchObject({key:{request_id:2},delivery_state:'outcome_unknown'});
  const halted=h.data(channel,'ALARM: Abort during cycle\n');expect(halted.some(effect=>effect.kind==='close_transport')).toBe(true);
  expect(completions(halted)[0]).toMatchObject({key:{request_id:3},result:{ok:true,value:{halt_reported:true,physical_stop_verified:false}}});
});
it('should retain submitted delivery until a firmware reply despite a full write receipt',()=>{
  const h=harness();const channel=h.open();const effects=h.send(2,{kind:'query',query_kind:'temperature'});const wire=effects.find(effect=>effect.kind==='write_bytes');
  if(!wire||wire.kind!=='write_bytes')throw new Error('missing write');
  const receipt=h.dispatch({kind:'transport_write_completed',key:wire.key,accepted_bytes:wire.bytes.length,delivery_state:'acknowledged',now_ms:2});
  expect(completions(receipt)).toHaveLength(0);
  expect(completions(h.data(channel,'T:20 /0\nok\n',3))[0]?.delivery_state).toBe('acknowledged');
});
it('should retire on a current adapter error while preserving explicit no-delivery evidence',()=>{
  const h=harness();h.open();const effects=h.send(2,{kind:'query',query_kind:'temperature'});const wire=effects.find(effect=>effect.kind==='write_bytes');if(!wire||wire.kind!=='write_bytes')throw new Error('missing write');
  const failed=h.dispatch({kind:'transport_error',key:wire.key,error:{code:'adapter',message:'sensitive board text must not leak',retryable:true},delivery_state:'not_sent',now_ms:2});
  expect(completions(failed)[0]?.delivery_state).toBe('not_sent');expect(writes(failed)).toEqual([]);
  expect(JSON.stringify(failed)).not.toContain('sensitive board text');
});
it('should parse WebSocket response bytes only on the selected command channel',()=>{
  const base=config();const h=harness({...base,profile:{...base.profile,transport:{kind:'websocket',url:'ws://controller.example/command'}}});const channel=h.open();
  expect(writes(h.send(2,{kind:'query',query_kind:'temperature'}))).toEqual(['M105\n']);
  const effects=h.dispatch({kind:'transport_response',key:channel,response:{status:101,headers:{},body:new TextEncoder().encode('T:20 /0\nok\n'),delivery_state:'sent_unacknowledged'},now_ms:2});
  expect(completions(effects)[0]?.result.ok).toBe(true);
});
