import type { CoreEvent, MachineEvent, PluginEvent, PackageEvent, Result, ScError } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
export type ServiceEvent = {service:'core';event:CoreEvent}|{service:'machine';event:MachineEvent}|{service:'plugin';event:PluginEvent}|{service:'package';event:PackageEvent};
interface Queued { value:ServiceEvent; replace_key?:string; }
/** Serial dispatch; effects finish routing before callbacks can enqueue another dispatch. */
export class EventPump {
 private cancel_scheduled?:()=>void;private queue:Queued[]=[]; private scheduled=false; private draining=false; private disposed=false;
 constructor(private readonly schedule:(callback:()=>void)=>(()=>void), private readonly consume:(value:ServiceEvent)=>void, private readonly on_error:(error:ScError)=>void, private readonly capacity=256, private readonly budget=32) {}
 enqueue(value:ServiceEvent, replace_key?:string):Result<void>{
  if(this.disposed)return failure('disposed','Browser event pump is closed.',false);
  if(replace_key){const index=this.queue.findIndex(item=>item.replace_key===replace_key);if(index>=0)this.queue.splice(index,1);}
  if(this.queue.length>=this.capacity)return failure('event_queue_full','Browser cannot accept more events. The originating operation was refused.');
  this.queue.push({value,...(replace_key?{replace_key}:{})});this.arm();return success(undefined);
 }
 private arm():void {if(this.scheduled||this.draining||this.disposed)return;this.scheduled=true;this.cancel_scheduled=this.schedule(()=>{this.cancel_scheduled=undefined;this.scheduled=false;this.drain();});}
 private drain():void {
  if(this.draining||this.disposed)return;this.draining=true;
  try{let remaining=this.budget;while(remaining-->0){const item=this.queue.shift();if(!item)break;try{this.consume(item.value);}catch(error){this.on_error(boundary_error(error,'Dispatch service event'));}}}
  finally{this.draining=false;if(this.queue.length)this.arm();}
 }
 /** Used only for orderly shutdown; no adapter promise is synchronously awaited. */
 drain_shutdown():void {let remaining=this.capacity*4;while(this.queue.length&&!this.disposed&&remaining-->0)this.drain();if(this.queue.length)this.on_error({code:'shutdown_budget',message:'Shutdown event work exceeded its bound; remaining owners are retired explicitly.',retryable:false});}
 dispose():void{this.cancel_scheduled?.();this.cancel_scheduled=undefined;this.disposed=true;this.queue=[];}
}
