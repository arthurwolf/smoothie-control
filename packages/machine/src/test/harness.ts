import type {MachineConfig, MachineEffect, MachineEvent, MachineIntent, MachineRequest, MachineService, RequestKey} from '@smoothie-control/contracts';
import {create_machine_service} from '../service';

/** In-memory effect driver; never opens a transport or connects to hardware. */
export function config(generation: 'v1'|'v2' = 'v2'): MachineConfig {
  return {profile:{id:'regression-profile',family:'smoothieware',firmware_generation:generation,transport:{kind:'serial',baud_rate:115200},axis_map:{linear:'X',rotary:'A'},units:{linear:'mm',rotary:'degree'},capabilities:{'protocol.grbl_mode':false,'query.modal_state':true,'query.status':true,'query.temperature':true,'query.endstops':true,'query.homing':true,'query.position':true,'query.job_progress':true,'job.list':true,'job.select':true,'job.start':true,'job.pause':true,'job.resume':true,'job.cancel':true,home:true,jog:true,console:true,stop:true}},limits:{max_receive_bytes:4096,max_write_bytes:128,max_queue_depth:4,connect_timeout_ms:100,read_timeout_ms:100,write_timeout_ms:50,max_receive_work_per_turn:4096},telemetry_policy:{stale_after_ms:100,poll_interval_ms:0},authorization_port:{authorize:()=>({ok:true,value:{allowed:true}})}};
}
export function request(id: number, intent: MachineIntent): MachineRequest {
  return {key:{session_id:1,request_id:id},intent,origin:{service:'platform',session_id:1},grant_ref:{session_id:1,token:'test-only-host-grant'}};
}
export function harness(configuration = config()): {service:MachineService; dispatch:(event:MachineEvent)=>readonly MachineEffect[]; send:(id:number,intent:MachineIntent,now?:number)=>readonly MachineEffect[]; open:()=>RequestKey; data:(key:RequestKey,text:string,now?:number)=>readonly MachineEffect[]} {
  const result = create_machine_service(configuration); if (!result.ok) throw new Error(result.error.code);
  const service=result.value;
  const dispatch=(event:MachineEvent):readonly MachineEffect[]=>{const result=service.dispatch(event);if(!result.ok)throw new Error(result.error.code);return result.value;};
  const send=(id:number,intent:MachineIntent,now=1)=>dispatch({kind:'request',request:request(id,intent),now_ms:now});
  const open=():RequestKey=>{const effects=send(100,{kind:'connect'});const effect=effects.find(effect=>effect.kind==='open_transport');if(!effect||effect.kind!=='open_transport')throw new Error('no open effect');dispatch({kind:'transport_opened',key:effect.key,now_ms:1});return effect.key;};
  const data=(key:RequestKey,text:string,now=1)=>dispatch({kind:'transport_data',key,bytes:new TextEncoder().encode(text),now_ms:now});
  return {service,dispatch,send,open,data};
}
export function writes(effects:readonly MachineEffect[]):string[] {return effects.flatMap(effect=>effect.kind==='write_bytes'||effect.kind==='websocket_send'?[new TextDecoder().decode(effect.bytes)]:[]);}
export function completions(effects:readonly MachineEffect[]) {return effects.filter((effect):effect is Extract<MachineEffect,{kind:'request_completed'}>=>effect.kind==='request_completed');}
