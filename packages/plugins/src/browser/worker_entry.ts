/// <reference lib="webworker" />
import { decode_request, encode_json, fields, type Json } from '../abi/codec';
import { inspect_module } from '../abi/module';
import { call_with_bytes, guest_span, type GuestExports } from '../abi/memory';
import { abi_status } from '../abi/errors';
import { ByteQueue, validate_budgets, type Budgets } from '../limits';
import { authorize, type GrantSnapshot } from '../policy';
import { route_operation } from '../operations';
import { valid_to_worker, type ToWorker, type FromWorker, type Header } from './worker_protocol';
const context=self as unknown as DedicatedWorkerGlobalScope;
let exports:GuestExports|undefined,limits:Budgets,grants:GrantSnapshot,queue:ByteQueue,delivery_mode:'push'|'pull'='push';
let identity:Header|undefined,receive_sequence=0,send_sequence=0,next_request=1,in_export=false,retired=false;
let host_epoch=0,worker_epoch=0;
const now_ms=():number=>host_epoch+performance.now()-worker_epoch;
let log_epoch=0,logs=0,dropped_logs=0;
const pending=new Map<number,number>();let pending_bytes=0;
function invoke(body:()=>number):number{in_export=true;try{return body();}finally{in_export=false;}}
/** Message headers never contain engine or memory references. */
function header():Header{if(!identity)throw new Error('Worker has no identity');return {protocol:1,session_id:identity.session_id,generation:identity.generation,key:identity.key,sequence:++send_sequence};}
function send(message:FromWorker,transfer:Transferable[]=[]):void{context.postMessage(message,transfer);}
function status_request(ptr:number,length:number):number{
  if(retired)return -8;if(!in_export||!exports)return -6;
  if(length>limits.json_bytes)return -5;
  const span=guest_span(exports.memory,ptr>>>0,length>>>0);if(!span)return -1;
  const bytes=span.slice(),request=decode_request(bytes,limits);if(!request.ok)return abi_status(request.error);
  const policy=authorize(request.value,grants);if(!policy.ok)return abi_status(policy.error);
  // Validate syntax synchronously; canonical service rechecks ownership and current policy.
  const routed=route_operation(request.value,{session_id:identity!.session_id,request_id:1},{session_id:identity!.session_id,plugin_id:'guest',interface_id:'pinned',package_id:'pinned',dialogs:new Set(),scene_revision:0},limits);
  // Dialog ownership is authoritative on the main thread, so close is accepted locally for later validation.
  if(request.value.operation==='dialog.close'&&(!fields(request.value.payload,['dialog_id','result'],['dialog_id'])||typeof request.value.payload.dialog_id!=='string'))return -1;
  if(!routed.ok&&request.value.operation!=='dialog.close')return abi_status(routed.error);
  if(pending.size>=limits.pending_requests||bytes.length>limits.queue_bytes-pending_bytes-queue.byte_length)return -5;if(next_request>0x7fffffff)return -7;
  const id=next_request++;pending.set(id,bytes.length);pending_bytes+=bytes.length;
  try{send({...header(),kind:'request',id,bytes:bytes.buffer as ArrayBuffer},[bytes.buffer as ArrayBuffer]);return id;}catch{pending_bytes-=pending.get(id)??0;pending.delete(id);return -9;}
}
function read_event(ptr:number,capacity:number):number{
  if(retired)return -8;if(!in_export||!exports)return -6;
  const event=queue.peek();if(ptr===0&&capacity===0)return event?.length??0;
  if(delivery_mode!=='pull')return -6;
  const span=guest_span(exports.memory,ptr>>>0,capacity>>>0);if(!span)return -1;
  if(!event)return 0;if(capacity>>>0<event.length)return -2;
  span.set(event);queue.shift();return event.length;
}
function host_log(level:number,ptr:number,length:number):number{
  if(retired)return -8;if(!in_export)return -6;if(!exports||level<0||level>4)return -1;if(length>>>0>limits.log_bytes)return -5;
  const now=now_ms();if(now-log_epoch>=1000){logs=0;log_epoch=now;}
  if(logs>=limits.logs_per_second){dropped_logs=Math.min(0x7fffffff,dropped_logs+1);return -5;}
  const span=guest_span(exports.memory,ptr>>>0,length>>>0);if(!span)return -1;
  try{const text=new TextDecoder('utf-8',{fatal:true,ignoreBOM:true}).decode(span);logs++;send({...header(),kind:'log',level,text,dropped:dropped_logs});dropped_logs=0;return 0;}catch{return -1;}
}
/** Compile occurs inside the Worker; admission rejects any start section before instantiation. */
async function handle(message:ToWorker):Promise<void>{
  if(message.kind==='load'){
    if(exports||identity)throw new Error('Duplicate Worker load');identity=message;
    const checked=validate_budgets(message.limits);if(!checked.ok)throw new Error(checked.error.message);limits=checked.value;
    host_epoch=message.now_ms;worker_epoch=performance.now();grants=message.grants;delivery_mode=message.delivery_mode;queue=new ByteQueue(limits);
    const bytes=new Uint8Array(message.bytes),inspection=inspect_module(bytes,limits);if(!inspection.ok)throw new Error(inspection.error.message);
    const module=await WebAssembly.compile(bytes);
    const instance=await WebAssembly.instantiate(module,{smoothie_control_v1:{host_request:status_request,host_read_event:read_event,host_log,host_now_ms:now_ms}});
    exports=instance.exports as unknown as GuestExports;
    if(exports.sc_abi_version()!==1)throw new Error('Unsupported guest ABI version');send({...header(),kind:'ready'});return;
  }
  identity={...identity!,key:message.key};
  if(message.kind==='grants'){if(message.grants.revision>grants.revision||message.grants.revision===grants.revision&&!message.grants.active)grants=message.grants;return;}
  if(!exports||in_export||retired)throw new Error('Guest not ready, retired or reentrant');
  try{
    let status:number;
    if(message.method==='sc_shutdown'){retired=true;status=invoke(()=>exports!.sc_shutdown());queue.clear();pending.clear();pending_bytes=0;}
    else{
      const envelope=message.envelope;if(envelope===undefined)throw new Error('Missing guest envelope');
      const encoded=encode_json(envelope,limits);if(!encoded.ok)throw new Error(encoded.error.message);
      if(message.method==='sc_on_event'){
        const response=envelope as {request_id?:number};if(response.request_id&&response.request_id>0){pending_bytes-=pending.get(response.request_id)??0;pending.delete(response.request_id);}
        if(encoded.value.length>limits.queue_bytes-pending_bytes-queue.byte_length||!queue.push(encoded.value))throw new Error('Event queue exhausted');
        if(delivery_mode==='pull'){status=invoke(()=>exports!.sc_on_event(0,0));if(status===0&&queue.length)throw new Error('Pull event wake returned without consuming its event');}
        else status=call_with_bytes(exports,'sc_on_event',queue.shift()!,invoke);
      }else status=call_with_bytes(exports,'sc_init',encoded.value,invoke);
    }
    if(!Number.isInteger(status)||status>0)throw new Error('Invalid guest return status');send({...header(),kind:'finished',status});
  }finally{in_export=false;}
}
let chain=Promise.resolve();
context.onmessage=(event:MessageEvent<unknown>):void=>{
  const raw=event.data;
  if(!valid_to_worker(raw)||raw.sequence!==receive_sequence+1||identity&&(raw.session_id!==identity.session_id||raw.generation!==identity.generation)){if(identity)send({...header(),kind:'trapped',message:'Invalid host Worker protocol'});return;}
  receive_sequence=raw.sequence;
  if(!['load','call','grants'].includes(raw.kind as string))return;
  chain=chain.then(()=>handle(raw as ToWorker)).catch((error:unknown)=>{retired=true;if(identity)send({...header(),kind:'trapped',message:(error instanceof Error?error.message:'Worker engine failure').slice(0,512)});});
};
// Static imports finish before the host sends any guest bytes.
context.postMessage('smoothie-plugin-worker-started');
