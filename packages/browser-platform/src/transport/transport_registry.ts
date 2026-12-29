import type { MachineEffect, RequestKey, Result } from '@smoothie-control/contracts';
import { failure, success, boundary_error } from '../result';
import { SerialTransport } from './serial_transport';
import { HttpTransport } from './http_transport';
import { WebsocketTransport } from './websocket_transport';
import type { BrowserTransportEnvironment, TransportContext, RawTransport, SerialPortFacade } from './types';
/** Only process-local picker-issued tokens can select a serial port. */
export class TransportRegistry {
 private ports=new Map<string,SerialPortFacade>();private transport?:RawTransport;private disposed=false;private serial_disconnect?:EventListener;private retiring=new Set<Promise<void>>();
 refresh_probe_observation?:(queued_ms?:number)=>Promise<void>;
 constructor(private readonly environment:BrowserTransportEnvironment,private readonly context:TransportContext,private readonly token:()=>string){}
 async pick_serial_port():Promise<Result<string>>{
  if(this.disposed||!this.environment.secure_context||!this.environment.serial)return failure('serial_unavailable','Web Serial requires a supported browser and secure context.',false);
  try{
   // Called synchronously from the shell gesture, before any other await.
   const pending=this.environment.serial.requestPort();const port=await pending;if(this.disposed)return failure('disposed','Port selection retired while permission was pending.',false);const existing=[...this.ports].find(([,value])=>value===port)?.[0];if(existing)return success(existing);if(this.ports.size>=16)return failure('port_limit','Too many selected ports; reload to release process-local selections.',false);const id=this.token();this.ports.set(id,port);return success(id);
  }catch(error){
   if(this.disposed)return failure('disposed','Port selection retired while permission was pending.',false);
   const name=error instanceof Error?error.name:'';
   if(name==='NotFoundError'||name==='AbortError')return failure('cancelled','No serial device was selected.',true);
   if(name==='NotAllowedError'||name==='SecurityError')return failure('permission_denied','Serial access was blocked.',true);
   return {ok:false,error:boundary_error(error,'Choose serial port')};
  }
 }
 async granted_ports():Promise<Result<readonly string[]>>{if(this.disposed)return failure('disposed','Port inventory owner is closed.',false);if(!this.environment.serial)return success([]);try{const ports=await this.environment.serial.getPorts();if(this.disposed)return failure('disposed','Port inventory retired during permission lookup.',false);const tokens:string[]=[];for(const port of ports){let id=[...this.ports].find(([,value])=>value===port)?.[0];if(!id){if(this.ports.size>=16)break;id=this.token();this.ports.set(id,port);}tokens.push(id);}return success(tokens);}catch(error){return {ok:false,error:boundary_error(error,'List granted serial ports')};}}
 async route(effect:Extract<MachineEffect,{kind:'open_transport'|'write_bytes'|'websocket_send'|'http_request'|'close_transport'}>):Promise<void>{
  if(effect.kind==='open_transport'){
   if(this.disposed||this.transport){this.error(effect.key,'transport_busy','A transport is already owned or the application is closed.');return;}
   const config=effect.config;let transport:RawTransport;
   const owned_context:TransportContext={...this.context,emit:event=>{const accepted=this.context.emit(event);if(event.kind==='transport_closed'&&this.transport===transport){this.transport=undefined;this.remove_disconnect();this.retire(transport,event.key);}return accepted;}};
   if(config.kind==='serial'){const port=config.port_id?this.ports.get(config.port_id):undefined;if(!port){this.error(effect.key,'serial_permission_required','Choose a serial port explicitly in connection setup.');return;}transport=new SerialTransport(port,owned_context);
    this.serial_disconnect=event=>{if(Object.is(event.target,port)){void transport.close(effect.key).catch(error=>this.error(effect.key,'serial_disconnect',boundary_error(error,'Close disconnected port').message));}};this.environment.serial?.addEventListener('disconnect',this.serial_disconnect);
   }else if(config.kind==='http')transport=new HttpTransport(this.environment,owned_context);else transport=new WebsocketTransport(this.environment,owned_context,this.refresh_probe_observation);
   this.transport=transport;const result=await transport.open(effect.key,config);if(!result.ok){this.context.emit({kind:'transport_error',key:effect.key,error:result.error,delivery_state:'not_sent',now_ms:this.context.now_ms()});try{await transport.dispose();}finally{if(this.transport===transport){this.transport=undefined;this.remove_disconnect();}}}return;
  }
  const transport=this.transport;
  if(effect.kind==='close_transport'){
   if(!transport){
    // A failed open can release ownership before the service requests closure.
    this.context.emit({kind:'transport_closed',key:effect.key,now_ms:this.context.now_ms()});return;
   }
   this.transport=undefined;this.remove_disconnect();await transport.close(effect.key);return;
  }
  if(!transport){this.error(effect.key,'transport_closed','No transport is open.');return;}
  if(effect.kind==='http_request'){if(transport instanceof HttpTransport)await transport.request(effect);else this.error(effect.key,'unsupported_transport_operation','Selected transport does not accept HTTP requests.');return;}
  await transport.write(effect.key,effect.bytes);
 }
 private retire(transport:RawTransport,key:RequestKey):void{const pending=transport.dispose().catch(()=>{this.context.emit({kind:'transport_error',key,error:{code:'transport_cleanup',message:'Owned transport cleanup reported a failure.',retryable:false},delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});}).finally(()=>this.retiring.delete(pending));this.retiring.add(pending);}
 async close_owned():Promise<void>{this.remove_disconnect();const transport=this.transport;this.transport=undefined;try{await transport?.dispose();}finally{await Promise.allSettled([...this.retiring]);}}
 private error(key:RequestKey,code:string,message:string):void{this.context.emit({kind:'transport_error',key,error:{code,message,retryable:true},delivery_state:'not_sent',now_ms:this.context.now_ms()});}
 private remove_disconnect():void{if(this.serial_disconnect)this.environment.serial?.removeEventListener('disconnect',this.serial_disconnect);this.serial_disconnect=undefined;}
 async dispose():Promise<void>{this.disposed=true;try{await this.close_owned();}finally{this.ports.clear();}}
}
