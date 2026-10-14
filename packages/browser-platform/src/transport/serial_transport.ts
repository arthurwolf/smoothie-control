import type { MachineEvent, RequestKey, Result, TransportConfig } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import type { RawTransport, SerialPortFacade, TransportContext } from './types';
/** Own one selected port and its streams. Framing and retry policy remain machine-owned. */
export class SerialTransport implements RawTransport {
 private reader?:ReadableStreamDefaultReader<Uint8Array>;
 private writer?:WritableStreamDefaultWriter<Uint8Array>;
 private closed=true;
 private retired=false;
 private opened=false;
 private generation=0;
 private queued_bytes=0;
 private queued_count=0;
 private writes:Promise<void>=Promise.resolve();
 private read_task?:Promise<void>;
 private cleanup:Promise<void>|undefined;private channel_key?:RequestKey;
 constructor(private readonly port:SerialPortFacade,private readonly context:TransportContext){}

 private emit(event:MachineEvent):void{
  const result=this.context.emit(event);
  if(!result.ok){this.closed=true;void this.release().catch(()=>undefined);}
 }

 /** Web Serial open has no AbortSignal: late completion closes this same owned port. */
 async open(key:RequestKey,config:TransportConfig):Promise<Result<void>>{
  if(config.kind!=='serial'||!Number.isSafeInteger(config.baud_rate)||config.baud_rate<=0)return failure('serial_configuration','A profile must supply valid serial settings.',false);
  if(this.opened||this.retired)return failure('transport_busy','Serial port ownership is unavailable.');
  this.channel_key=key;const generation=++this.generation;
  let timer:ReturnType<typeof setTimeout>|undefined;
  try{
   const pending=this.port.open({baudRate:config.baud_rate}).then(async()=>{
    if(this.retired||generation!==this.generation){try{await this.port.close();}catch(error){this.cleanup_error(error);}return false;}
    this.opened=true;return true;
   });
   const deadline=new Promise<false>(resolve=>{timer=setTimeout(()=>{this.retired=true;this.generation++;resolve(false);},this.context.limits.connect_timeout_ms);});
   const opened=await Promise.race([pending,deadline]);
   if(!opened)return failure('serial_open_retired','Serial open was cancelled or exceeded its deadline. Any late open is closed without sending commands.');
   if(!this.port.readable||!this.port.writable){await this.release();return failure('serial_streams','Selected port has no readable/writable streams.');}
   this.reader=this.port.readable.getReader();this.writer=this.port.writable.getWriter();this.closed=false;
   this.emit({kind:'transport_opened',key,now_ms:this.context.now_ms()});
   this.read_task=this.read_loop(key);
   void this.read_task.catch(error=>this.emit({kind:'transport_error',key,error:boundary_error(error,'Read serial stream'),delivery_state:'outcome_unknown',now_ms:this.context.now_ms()}));
   return success(undefined);
  }catch(error){await this.release();return {ok:false,error:boundary_error(error,'Open selected serial port')};}
  finally{if(timer!==undefined)clearTimeout(timer);}
 }

 private async read_loop(key:RequestKey):Promise<void>{
  let work=0;
  try{
   while(!this.closed&&this.reader){
    const next=await this.reader.read();if(next.done)break;
    if(next.value.byteLength>this.context.limits.max_receive_bytes){this.emit({kind:'transport_error',key,error:{code:'receive_limit',message:'Serial receive chunk exceeds host limit.',retryable:false},delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});break;}
    this.emit({kind:'transport_data',key,bytes:next.value.slice(),now_ms:this.context.now_ms()});
    work+=next.value.byteLength;
    if(work>=this.context.limits.max_receive_work_per_turn){work=0;await new Promise<void>(resolve=>setTimeout(resolve,0));}
   }
  }catch(error){
   if(!this.closed)this.emit({kind:'transport_error',key,error:boundary_error(error,'Read serial; check device connection'),delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});
  }finally{
   const unexpected=!this.closed;this.closed=true;
   await this.release();
   if(unexpected)this.emit({kind:'transport_closed',key,now_ms:this.context.now_ms()});
  }
 }

 /** The owned copy survives until one local acceptance or truthful uncertain failure. */
 async write(key:RequestKey,bytes:Uint8Array):Promise<void>{
  const limits=this.context.limits;
  if(this.closed||!this.writer||bytes.byteLength>limits.max_write_bytes||this.queued_count>=limits.max_queue_depth||this.queued_bytes+bytes.byteLength>limits.max_write_bytes){this.emit({kind:'transport_error',key,error:{code:'serial_write_refused',message:'Serial port is closed or transmit bounds were exceeded.',retryable:true},delivery_state:'not_sent',now_ms:this.context.now_ms()});return;}
  const owned=bytes.slice();this.queued_count++;this.queued_bytes+=owned.byteLength;
  const operation=async():Promise<void>=>{
   let attempted=false;let timer:ReturnType<typeof setTimeout>|undefined;
   try{
    const writer=this.writer;
    if(this.closed||!writer){this.emit({kind:'transport_error',key,error:{code:'cancelled',message:'Serial write cancelled before delivery.',retryable:true},delivery_state:'not_sent',now_ms:this.context.now_ms()});return;}
    attempted=true;
    const expired=new Promise<never>((_,reject)=>{timer=setTimeout(()=>reject(new DOMException('Serial write deadline','TimeoutError')),limits.write_timeout_ms);});
    await Promise.race([writer.write(owned),expired]);
    this.emit({kind:'transport_write_completed',key,accepted_bytes:owned.byteLength,delivery_state:'sent_unacknowledged',now_ms:this.context.now_ms()});
   }catch(error){
    this.emit({kind:'transport_error',key,error:boundary_error(error,'Write serial bytes'),delivery_state:attempted?'outcome_unknown':'not_sent',now_ms:this.context.now_ms()});
    this.closed=true;await this.release();if(this.channel_key)this.emit({kind:'transport_closed',key:this.channel_key,now_ms:this.context.now_ms()});
   }finally{if(timer!==undefined)clearTimeout(timer);this.queued_count--;this.queued_bytes-=owned.byteLength;}
  };
  this.writes=this.writes.then(operation,operation);await this.writes;
 }

 /** Reentrant read/close paths share one cleanup promise instead of closing locked streams. */
 private release():Promise<void>{
  if(this.cleanup)return this.cleanup;
  const reader=this.reader;this.reader=undefined;
  const writer=this.writer;this.writer=undefined;
  this.cleanup=(async()=>{
   if(reader){try{await reader.cancel();}catch(error){this.cleanup_error(error);}try{reader.releaseLock();}catch(error){this.cleanup_error(error);}}
   if(writer){try{await writer.abort();}catch(error){this.cleanup_error(error);}try{writer.releaseLock();}catch(error){this.cleanup_error(error);}}
   if(this.opened){this.opened=false;try{await this.port.close();}catch(error){this.cleanup_error(error);}}
  })();
  return this.cleanup;
 }

 private cleanup_error(error:unknown):void{if(this.channel_key)this.context.emit({kind:'transport_error',key:this.channel_key,error:boundary_error(error,'Release owned serial resources'),delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});}
 async close(key:RequestKey):Promise<void>{this.retired=true;this.generation++;this.closed=true;await this.release();this.emit({kind:'transport_closed',key,now_ms:this.context.now_ms()});}
 async dispose():Promise<void>{this.retired=true;this.generation++;this.closed=true;await this.release();await this.writes;await this.read_task;}
}
