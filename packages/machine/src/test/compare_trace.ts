import {deepStrictEqual} from 'node:assert/strict';
import type {JsonValue,MachineEffect} from '@smoothie-control/contracts';
import {harness} from './harness';

/** Compare selected canonical observables; this is bounded coverage, not universal parity. */
function normalize(effects:readonly MachineEffect[]):JsonValue[] {
  return effects.map(effect=>{
    if(effect.kind==='snapshot_changed')return {kind:effect.kind,connection_state:effect.snapshot.connection_state,machine_state:effect.snapshot.machine_state,job_state:effect.snapshot.job.state,session_id:effect.snapshot.session_id,job_path:effect.snapshot.job.path??null};
    if(effect.kind==='diagnostic')return {kind:effect.kind,error:effect.error.code};
    if(effect.kind==='request_completed')return {kind:effect.kind,key:{...effect.key},ok:effect.result.ok,error:effect.result.ok?null:effect.result.error.code,delivery_state:effect.delivery_state};
    if(effect.kind==='write_bytes'||effect.kind==='websocket_send')return {kind:effect.kind,key:{...effect.key},text:new TextDecoder().decode(effect.bytes)};
    if(effect.kind==='open_transport'||effect.kind==='close_transport')return {kind:effect.kind,key:{...effect.key}};
    throw new Error('Unexpected HTTP effect in serial trace');
  });
}
/** Literal event sequence shared with the independently compiled native trace driver. */
function typescript_trace():JsonValue[] {
  const h=harness();const turns:JsonValue[]=[];
  let effects=h.send(1,{kind:'connect'});const opened=effects.find(effect=>effect.kind==='open_transport');if(!opened||opened.kind!=='open_transport')throw new Error('Missing open effect');const channel=opened.key;
  turns.push(normalize(effects));turns.push(normalize(h.dispatch({kind:'transport_opened',key:channel,now_ms:1})));
  turns.push(normalize(h.send(2,{kind:'query',query_kind:'temperature'})));
  turns.push(normalize(h.send(3,{kind:'job_select',path:'part one.nc'})));
  turns.push(normalize(h.dispatch({kind:'cancel_request',key:{session_id:1,request_id:2},now_ms:1})));
  turns.push(normalize(h.data(channel,'T:20 /0\nok\n')));
  turns.push(normalize(h.data(channel,'File selected\nok\n')));
  turns.push(normalize(h.send(4,{kind:'job_start'})));turns.push(normalize(h.data(channel,'ok\n')));
  turns.push(normalize(h.send(5,{kind:'query',query_kind:'job_progress'})));turns.push(normalize(h.data(channel,'SD printing byte 20/100\nok\n')));
  turns.push(normalize(h.send(6,{kind:'disconnect'})));turns.push(normalize(h.dispatch({kind:'cancel_request',key:{session_id:1,request_id:6},now_ms:1})));
  turns.push(normalize(h.dispatch({kind:'transport_closed',key:channel,now_ms:1})));
  turns.push(normalize(h.dispatch({kind:'transport_opened',key:channel,now_ms:1})));
  return turns;
}
const executable=Bun.argv[2];if(!executable)throw new Error('Pass the verified native regression executable');
const native=Bun.spawnSync([executable,'--trace']);if(native.exitCode!==0)throw new Error(new TextDecoder().decode(native.stderr));
const parsed:unknown=JSON.parse(new TextDecoder().decode(native.stdout));
deepStrictEqual(parsed,typescript_trace());
console.log(JSON.stringify({type:'summary',suite:'machine-cross-language-trace',turns:15,status:'passed'}));
