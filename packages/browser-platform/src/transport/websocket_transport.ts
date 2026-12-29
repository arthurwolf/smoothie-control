import type { MachineEvent, RequestKey, Result, TransportConfig } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import type { RawTransport, BrowserTransportEnvironment, TransportContext } from './types';
/** WebSocket Origin is a handshake policy, distinct from fetch CORS. */
export class WebsocketTransport implements RawTransport {
 private socket?:WebSocket;private generation=0;private opening_cancel?:()=>void;private receive:Promise<void>=Promise.resolve();private queued_messages=0;
 constructor(private readonly environment:BrowserTransportEnvironment,private readonly context:TransportContext,
             private readonly refresh_probe_observation?:(queued_ms?:number)=>Promise<void>){}
 private emit(event:MachineEvent):void{const accepted=this.context.emit(event);if(!accepted.ok)void this.dispose();}
 async open(key:RequestKey,config:TransportConfig):Promise<Result<void>>{
  if(config.kind!=='websocket')return failure('transport_configuration','Expected WebSocket profile.',false);
  try{const url=new URL(config.url);if(!['ws:','wss:'].includes(url.protocol)||url.username||url.password||url.hash)return failure('transport_url','Choose a WebSocket URL without embedded credentials.',false);
   if(this.environment.origin.startsWith('https:')&&url.protocol!=='wss:')return failure('mixed_content','HTTPS hosting requires secure WebSocket access.',false);
   const generation=++this.generation;const socket=this.environment.create_websocket(url.href);this.socket=socket;socket.binaryType='arraybuffer';
   return await new Promise<Result<void>>(resolve=>{
    let settled=false;let opened=false;const finish=(result:Result<void>):void=>{if(settled)return;settled=true;clearTimeout(timer);this.opening_cancel=undefined;resolve(result);};
    const timer=setTimeout(()=>{finish(failure('connection_timeout','WebSocket connection deadline exceeded.'));socket.close();},this.context.limits.connect_timeout_ms);
    this.opening_cancel=()=>finish(failure('cancelled','WebSocket open cancelled.'));
    socket.onopen=()=>{if(generation!==this.generation){socket.close();finish(failure('cancelled','Stale WebSocket connection.'));return;}opened=true;this.emit({kind:'transport_opened',key,now_ms:this.context.now_ms()});finish(success(undefined));};
    socket.onerror=()=>{if(generation!==this.generation)return;const error={code:'websocket_error',message:'WebSocket failed; check endpoint, Origin, TLS and browser local-network policy.',retryable:true};if(!settled)finish({ok:false,error});else this.emit({kind:'transport_error',key,error,delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});};
    socket.onclose=()=>{finish(failure('connection_closed','WebSocket closed before opening.'));if(opened&&generation===this.generation)this.emit({kind:'transport_closed',key,now_ms:this.context.now_ms()});};
    let line_started:number|undefined;
    let refreshed=false;
    socket.onmessage=event=>{
     if(generation!==this.generation)return;
     if(this.queued_messages>=this.context.limits.max_queue_depth){this.emit({kind:'transport_error',key,error:{code:'receive_queue_full',message:'WebSocket receive queue exceeded host bounds.',retryable:false},delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});socket.close();return;}
     const arrived=this.context.now_ms();
     const data:unknown=event.data;this.queued_messages++;
     this.receive=this.receive.then(async()=>{
      if(generation!==this.generation)return;
      let bytes:Uint8Array;
      if(typeof data==='string'){if(data.length>this.context.limits.max_receive_bytes)throw new Error('Message limit');bytes=new TextEncoder().encode(data);}
      else if(data instanceof ArrayBuffer)bytes=new Uint8Array(data);else if(data instanceof Blob){if(data.size>this.context.limits.max_receive_bytes)throw new Error('Message limit');bytes=new Uint8Array(await data.arrayBuffer());}else throw new Error('Unsupported message');
      if(bytes.byteLength>this.context.limits.max_receive_bytes)throw new Error('Message limit');
      // V2 "get status" sends Idle|MPos:... without angle brackets.
      // Both formats delimit fields with |, even across socket fragments.
      // Refresh before delivery. Only the machine service can accept a report.
      if(this.refresh_probe_observation && generation===this.generation){
       // A fragmented report must not reset its own clock on each field.
       // Count time waiting behind earlier asynchronous reads as well.
       let started:number|undefined;
       for(const byte of bytes){
        if(byte===10||byte===13){line_started=undefined;refreshed=false;continue;}
        line_started??=arrived;
        if(byte===0x7c&&!refreshed){started??=line_started;refreshed=true;}
       }
       if(started!==undefined)await this.refresh_probe_observation(this.context.now_ms()-started);
      }
      if(generation===this.generation)this.emit({kind:'transport_data',key,bytes:bytes.slice(),now_ms:this.context.now_ms()});
     }).catch(error=>{if(generation===this.generation){this.emit({kind:'transport_error',key,error:boundary_error(error,'Read WebSocket message'),delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});socket.close();}}).finally(()=>{this.queued_messages--;});
    };
   });
  }catch(error){return {ok:false,error:boundary_error(error,'Open WebSocket controller')};}
 }
 async write(key:RequestKey,bytes:Uint8Array):Promise<void>{
  const socket=this.socket;if(!socket||socket.readyState!==1||bytes.byteLength>this.context.limits.max_write_bytes||socket.bufferedAmount+bytes.byteLength>this.context.limits.max_write_bytes){this.emit({kind:'transport_error',key,error:{code:'websocket_write_refused',message:'WebSocket is closed or transmit buffer is full.',retryable:true},delivery_state:'not_sent',now_ms:this.context.now_ms()});return;}
  try{socket.send(bytes.slice());this.emit({kind:'transport_write_completed',key,accepted_bytes:bytes.byteLength,delivery_state:'sent_unacknowledged',now_ms:this.context.now_ms()});}
  catch(error){this.emit({kind:'transport_error',key,error:boundary_error(error,'Send WebSocket bytes'),delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});}
 }
 async close(key:RequestKey):Promise<void>{await this.dispose();this.emit({kind:'transport_closed',key,now_ms:this.context.now_ms()});}
 async dispose():Promise<void>{this.generation++;this.opening_cancel?.();const socket=this.socket;this.socket=undefined;if(socket){socket.onopen=null;socket.onmessage=null;socket.onerror=null;socket.onclose=null;socket.close();}await this.receive;}
}
