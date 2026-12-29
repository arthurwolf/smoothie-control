import {deepStrictEqual} from 'node:assert/strict';
import type {MachineConfig,MachineEffect,MachineEvent,MachineIntent,MachineSnapshot,ScError} from '@smoothie-control/contracts';
import {config,harness} from './harness';

interface TraceEvent {kind:string;now_ms?:number;id?:number;session_id?:number;intent?:MachineIntent;text?:string;channel?:number;allowed?:boolean;observation?:unknown;accepted_bytes?:number;delivery_state?:string;error?:string;expect_commands?:string[];expect_error?:string;expect_snapshot?:Record<string,unknown>;expect_result?:Record<string,unknown>}
interface Scenario {name:string;firmware_version?:string;limits?:{max_write_bytes?:number;max_response_bytes?:number};output_mapping?:boolean;generation?:'v1'|'v2';capabilities?:Record<string,boolean>;events:TraceEvent[]}
interface Fixture {version:number;scenarios:Scenario[]}
/** Strip wording only from objects that have the structured error signature. */
function without_error_messages(value:unknown):unknown {
 if(Array.isArray(value))return value.map(without_error_messages);
 if(value===null||typeof value!=='object')return value;
 const record=value as Record<string,unknown>;const is_error=typeof record.code==='string'&&typeof record.message==='string';
 return Object.fromEntries(Object.entries(record).filter(([key])=>!(is_error&&key==='message')).map(([key,item])=>[key,without_error_messages(item)]));
}
/** Preserve machine-readable failure semantics, canonicalizing absent details to an empty object. */
function failure(error:ScError):unknown {return {code:error.code,retryable:error.retryable??false,...(error.path===undefined?{}:{path:error.path}),...(error.source_line===undefined?{}:{source_line:error.source_line}),...(error.source_column===undefined?{}:{source_column:error.source_column}),details:without_error_messages(error.details??{})};}
/** Before the first status report, an absent coordinate map and an empty map carry the same observation. */
function trace_snapshot(snapshot:MachineSnapshot):MachineSnapshot {
 return {
  ...snapshot,
  status_work_axes: snapshot.status_work_axes ?? {},
  status_machine_axes: snapshot.status_machine_axes ?? {},
 };
}
/** Keep every snapshot field and result value; omit only human diagnostic wording. */
function normalize(effects:readonly MachineEffect[]):unknown[] {
 return effects.map(effect=>{
  if(effect.kind==='snapshot_changed')return {kind:effect.kind,snapshot:trace_snapshot(effect.snapshot)};
  if(effect.kind==='diagnostic')return {kind:effect.kind,error:effect.error.code,failure:failure(effect.error)};
  if(effect.kind==='request_completed')return {kind:effect.kind,key:effect.key,ok:effect.result.ok,value:effect.result.ok?without_error_messages(effect.result.value):null,failure:effect.result.ok?null:failure(effect.result.error),error:effect.result.ok?null:effect.result.error.code,delivery_state:effect.delivery_state,acknowledged_meaning:effect.acknowledged_meaning??null};
  if(effect.kind==='write_bytes'||effect.kind==='websocket_send')return {kind:effect.kind,key:effect.key,text:new TextDecoder().decode(effect.bytes)};
  if(effect.kind==='open_transport'||effect.kind==='close_transport')return {kind:effect.kind,key:effect.key};
  if(effect.kind==='http_request')return {kind:effect.kind,key:effect.key,method:effect.method,path:effect.path,headers:effect.headers,text:new TextDecoder().decode(effect.body)};
  throw new Error(`Unhandled machine effect: ${effect.kind}`);
 });
}
/** Replay fixture events without opening a real transport. Explicit channel aliases preserve stale keys. */
function run(scenario:Scenario):unknown {
 let allowed=true;const base=config(scenario.generation??'v2');
 const configuration:MachineConfig={...base,limits:{...base.limits,...scenario.limits},profile:{...base.profile,...(scenario.firmware_version ? {firmware_version:scenario.firmware_version} : {}),axis_map:{x:'X',y:'Y',z:'Z'},units:{x:'mm',y:'mm',z:'mm',...(scenario.output_mapping?{laser:'normalized'}:{})},...(scenario.output_mapping?{output_map:[{id:'laser',kind:'spindle' as const,unit:'normalized',min:0,max:1,write:{on_code:'M3',off_code:'M5',parameter:'S' as const}}]}:{}),capabilities:{...base.profile.capabilities,override:true,'override.feed':true,'override.flow':true,babystep:true,z_offset:true,tool:true,work_offset:true,'query.job_time':true,...scenario.capabilities}},authorization_port:{authorize:()=>({ok:true,value:{allowed}})}};
 const h=harness(configuration);const channels=new Map<number,{session_id:number;request_id:number}>();let next_channel=0;let snapshot:unknown=null;
 const turns=[];
 for(const entry of scenario.events){
  if(entry.kind==='authorize'){allowed=entry.allowed??false;turns.push({effects:[],snapshot:snapshot});continue;}
  const now_ms=entry.now_ms??1;const key=channels.get(entry.channel??next_channel)??{session_id:entry.session_id??1,request_id:entry.id??0};
  let event:MachineEvent;
  if(entry.kind==='request')event={kind:'request',now_ms,request:{key:{session_id:entry.session_id??1,request_id:entry.id??0},intent:entry.intent!,origin:{service:'platform',session_id:entry.session_id??1},grant_ref:{session_id:entry.session_id??1,token:'test-only-host-grant'}}};
  else if(entry.kind==='transport_data')event={kind:'transport_data',now_ms,key,bytes:new TextEncoder().encode(entry.text??'')};
  else if(entry.kind==='host_observation')event={kind:'host_observation',now_ms,observation:entry.observation as Extract<MachineEvent,{kind:'host_observation'}>['observation']};
  else if(entry.kind==='transport_error')event={kind:'transport_error',now_ms,key,error:{code:entry.error??'io_failure',message:'fixture transport error',retryable:false},delivery_state:(entry.delivery_state??'outcome_unknown') as Extract<MachineEvent,{kind:'transport_error'}>['delivery_state']};
  else if(entry.kind==='transport_write_completed')event={kind:'transport_write_completed',now_ms,key:{session_id:entry.session_id??1,request_id:entry.id??0},accepted_bytes:entry.accepted_bytes??0,delivery_state:(entry.delivery_state??'sent_unacknowledged') as Extract<MachineEvent,{kind:'transport_write_completed'}>['delivery_state']};
  else if(entry.kind==='tick'||entry.kind==='shutdown')event={kind:entry.kind,now_ms};
  else event={kind:entry.kind,key:entry.kind==='cancel_request'?{session_id:entry.session_id??1,request_id:entry.id??0}:key,now_ms} as MachineEvent;
  const result=h.service.dispatch(event);const effects=result.ok?result.value:[];
  for(const effect of effects)if(effect.kind==='open_transport')channels.set(++next_channel,effect.key);
  for(const effect of effects)if(effect.kind==='snapshot_changed')snapshot=trace_snapshot(effect.snapshot);
  const normalized=normalize(effects);
  if(entry.expect_commands)deepStrictEqual(effects.flatMap(effect=>effect.kind==='write_bytes'||effect.kind==='websocket_send'?[new TextDecoder().decode(effect.bytes)]:[]),entry.expect_commands,`${scenario.name}: command expectation ${JSON.stringify(normalized)}`);
  if(entry.expect_error){const errors=effects.flatMap(effect=>effect.kind==='diagnostic'?[effect.error.code]:effect.kind==='request_completed'&&!effect.result.ok?[effect.result.error.code]:[]);if(!errors.includes(entry.expect_error))throw new Error(`${scenario.name}: missing ${entry.expect_error}: ${JSON.stringify(normalized)}`);}
  if(entry.expect_result){const completion=effects.find(effect=>effect.kind==='request_completed'&&effect.result.ok);if(!completion||completion.kind!=='request_completed'||!completion.result.ok)throw new Error(`${scenario.name}: missing successful completion`);for(const [path,expected] of Object.entries(entry.expect_result)){let actual:unknown=completion.result.value;for(const part of path.split('.'))actual=actual!==null&&typeof actual==='object'?(actual as Record<string,unknown>)[part]:undefined;deepStrictEqual(actual,expected,`${scenario.name}: result ${path}`);}}
  if(entry.expect_snapshot)for(const [path,expected] of Object.entries(entry.expect_snapshot)){let actual:unknown=snapshot;for(const part of path.split('.'))actual=actual!==null&&typeof actual==='object'?(actual as Record<string,unknown>)[part]:undefined;deepStrictEqual(actual,expected,`${scenario.name}: snapshot ${path}`);}
  turns.push({effects:normalized,snapshot:snapshot,dispatch_error:result.ok?null:result.error.code,dispatch_failure:result.ok?null:failure(result.error)});
 }
 return {name:scenario.name,turns};
}
const executable=Bun.argv[2];if(!executable)throw new Error('Pass verified sc_machine_parity_trace executable');
const fixture_path=Bun.argv[3]??new URL('../../../../contracts/fixtures/machine-parity-v0.1.json',import.meta.url).pathname;
const fixture=await Bun.file(fixture_path).json() as Fixture;
if(executable==='--typescript'){console.log(JSON.stringify(fixture.scenarios.map(run)));process.exit(0);}
const native=Bun.spawnSync([executable,fixture_path]);if(native.exitCode!==0)throw new Error(new TextDecoder().decode(native.stderr));
const expected=fixture.scenarios.map(run);deepStrictEqual(JSON.parse(new TextDecoder().decode(native.stdout)),expected);
console.log(JSON.stringify({type:'summary',suite:'machine-shared-parity',scenarios:fixture.scenarios.length,turns:fixture.scenarios.reduce((sum,item)=>sum+item.events.length,0),status:'passed'}));
