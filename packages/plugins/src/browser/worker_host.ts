import type { PluginEvent, PluginService, RequestKey, Result } from '@smoothie-control/contracts';
import { failure } from '../abi/errors';
import { decode_request, type Json } from '../abi/codec';
import { type GrantSnapshot } from '../policy';
import { SerialPluginService } from '../service';
import type { Budgets } from '../limits';
import type { EnginePort, EnqueuePluginEvent } from '../engine';
import { valid_from_worker, type ToWorker, type Header } from './worker_protocol';
const WORKER_STARTUP_MS = 30_000;
interface WorkerOwner { worker:Worker; generation:number; sequence:number; receive_sequence:number; session_id:number; key:RequestKey; limits:Budgets; grants:GrantSnapshot; deadline?:ReturnType<typeof setTimeout>; pending_load?:{bytes:ArrayBuffer;delivery_mode:'push'|'pull'}; closed:boolean; ready:boolean; in_flight:boolean; }
export interface BrowserEngineOptions { worker_url:URL; enqueue:EnqueuePluginEvent; now_ms:()=>number; worker_factory?:(url:URL)=>Worker; log?:(record:{session_id:number;level:number;text:string;dropped:number})=>void; }
/** Main thread owns termination and policy. Guests never receive DOM or transport handles. */
export class BrowserWorkerEngine implements EnginePort {
  readonly hard_interruption_supported=true;
  readonly owns_load_deadline=true;
  private owners=new Map<number,WorkerOwner>();
  private next_generation=1;
  private disposed=false;
  constructor(private readonly options:BrowserEngineOptions){}
  load(input:{session_id:number;key:RequestKey;bytes:Uint8Array;limits:Budgets;grants:GrantSnapshot;delivery_mode:'push'|'pull'}):Result<void>{
    if(this.disposed||this.owners.has(input.session_id)||this.next_generation>0xffffffff)return failure('invalid_state','Worker instance collision');
    try{
      const worker=this.options.worker_factory?.(this.options.worker_url)??new Worker(this.options.worker_url,{type:'module',name:`smoothie-plugin-${input.session_id}`});
      const owner:WorkerOwner={worker,generation:this.next_generation++,sequence:0,receive_sequence:0,session_id:input.session_id,key:input.key,limits:input.limits,grants:input.grants,closed:false,ready:false,in_flight:true};
      this.owners.set(input.session_id,owner);
      worker.onmessage=(event:MessageEvent<unknown>):void=>this.receive(owner,event.data);
      worker.onerror=(event:ErrorEvent):void=>{event.preventDefault();this.fail(owner,'Worker execution error');};
      worker.onmessageerror=():void=>this.fail(owner,'Worker message decode failed');
      owner.pending_load={bytes:input.bytes.slice().buffer as ArrayBuffer,delivery_mode:input.delivery_mode};
      owner.deadline=setTimeout(()=>this.fail(owner,'Plugin Worker startup timed out'),WORKER_STARTUP_MS);
      return {ok:true,value:undefined};
    }catch{this.terminate(input.session_id);return failure('unavailable','Cannot create plugin Worker');}
  }
  call(input:{session_id:number;key:RequestKey;method:'sc_init'|'sc_on_event'|'sc_shutdown';envelope?:Json}):Result<void>{
    const owner=this.owners.get(input.session_id);if(!owner||owner.closed)return failure('retired_session','Worker is retired');
    if(!owner.ready||owner.in_flight)return failure('invalid_state','Worker export already active or not ready');
    owner.key=input.key;owner.in_flight=true;
    try{owner.worker.postMessage({...this.header(owner,input.key),kind:'call',method:input.method,...(input.envelope===undefined?{}:{envelope:input.envelope})} satisfies ToWorker);this.deadline(owner,input.key);return {ok:true,value:undefined};}
    catch{owner.in_flight=false;return failure('unavailable','Cannot schedule Worker export');}
  }
  update_grants(session_id:number,grants:GrantSnapshot):void{
    const owner=this.owners.get(session_id);if(!owner||owner.closed)return;owner.grants=grants;
    if(owner.pending_load)return;
    try{owner.worker.postMessage({...this.header(owner,owner.key),kind:'grants',grants} satisfies ToWorker);}catch{this.fail(owner,'Cannot update Worker policy');}
  }
  terminate(session_id:number):boolean{
    const owner=this.owners.get(session_id);if(!owner)return true;
    // Retire identity before terminate; queued messages cannot resurrect it.
    owner.closed=true;this.owners.delete(session_id);if(owner.deadline)clearTimeout(owner.deadline);
    owner.worker.onmessage=null;owner.worker.onerror=null;owner.worker.onmessageerror=null;owner.worker.terminate();return true;
  }
  dispose():void{this.disposed=true;for(const session_id of [...this.owners.keys()])this.terminate(session_id);}
  private header(owner:WorkerOwner,key:RequestKey):Header{return {protocol:1,session_id:owner.session_id,generation:owner.generation,sequence:++owner.sequence,key};}
  private deadline(owner:WorkerOwner,key:RequestKey):void{
    if(owner.deadline)clearTimeout(owner.deadline);
    owner.deadline=setTimeout(()=>{if(owner.closed)return;this.terminate(owner.session_id);this.options.enqueue({kind:'deadline_expired',key,now_ms:this.options.now_ms()});},owner.limits.deadline_ms);
  }
  private fail(owner:WorkerOwner,message:string):void{
    if(owner.closed)return;const key=owner.key;this.terminate(owner.session_id);
    this.options.enqueue({kind:'execution_trapped',key,error:{code:'guest_trap',message:message.slice(0,512),retryable:false},now_ms:this.options.now_ms()});
  }
  private receive(owner:WorkerOwner,value:unknown):void{
    if(owner.closed)return;
    if(owner.pending_load){
      if(value!=='smoothie-plugin-worker-started'){this.fail(owner,'Invalid Worker startup message');return;}
      const {bytes,delivery_mode}=owner.pending_load;
      owner.pending_load=undefined;
      try{
        owner.worker.postMessage({...this.header(owner,owner.key),kind:'load',bytes,limits:owner.limits,grants:owner.grants,delivery_mode,now_ms:this.options.now_ms()} satisfies ToWorker,[bytes]);
        this.deadline(owner,owner.key);
      }catch{this.fail(owner,'Cannot schedule Worker load');}
      return;
    }
    if(!valid_from_worker(value,owner.limits.json_bytes)||value.session_id!==owner.session_id||value.generation!==owner.generation||value.sequence!==owner.receive_sequence+1){this.fail(owner,'Invalid Worker protocol or generation');return;}
    owner.receive_sequence=value.sequence;
    if(value.kind==='request'){
      const request=decode_request(new Uint8Array(value.bytes),owner.limits);
      if(!request.ok){this.fail(owner,'Invalid Worker request envelope');return;}
      // The service rechecks authoritative grants. Keep accepted ID even on a main-thread denial.
      const guest_request={operation:request.value.operation,request_id:value.id,payload:request.value.payload};
      this.options.enqueue({kind:'guest_request',session_id:owner.session_id,request:guest_request,now_ms:this.options.now_ms()});return;
    }
    if(value.kind==='log'){try{this.options.log?.({session_id:owner.session_id,level:value.level,text:value.text,dropped:value.dropped});}catch{/* Logging cannot become an operation or kill the owner. */}return;}
    if(value.key.session_id!==owner.key.session_id||value.key.request_id!==owner.key.request_id){this.fail(owner,'Unexpected Worker completion key');return;}
    if(!owner.in_flight){this.fail(owner,'Unexpected Worker completion while idle');return;}
    if(owner.deadline)clearTimeout(owner.deadline);owner.deadline=undefined;owner.in_flight=false;
    if(value.kind==='trapped'){this.fail(owner,value.message);return;}
    if(value.kind==='ready'){if(owner.ready){this.fail(owner,'Duplicate Worker readiness');return;}owner.ready=true;}
    const result=value.kind==='finished'&&value.status<0?failure<null>('guest_error',`Guest returned ${value.status}`):{ok:true as const,value:null};
    this.options.enqueue({kind:'execution_finished',key:value.key,result,now_ms:this.options.now_ms()});
  }
}
/** Attach the package-owned Worker adapter to the canonical service. Enqueue must be FIFO and nonreentrant. */
export function bind_browser_engine(service:PluginService,options:BrowserEngineOptions):Result<BrowserWorkerEngine>{
  if(!(service instanceof SerialPluginService))return failure('invalid_state','Foreign plugin service');
  const engine=new BrowserWorkerEngine(options),bound=service.bind_engine(engine);
  if(!bound.ok){engine.dispose();return bound;}return {ok:true,value:engine};
}
