import type { MachineEffect, RequestKey, Result, TransportConfig } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import { bounded_stream } from '../content/source';
import type { RawTransport, BrowserTransportEnvironment, TransportContext } from './types';
/** Origin policy is enforced by the browser; no opaque-response or proxy workaround. */
export class HttpTransport implements RawTransport {
 private base?:URL;private controllers=new Set<AbortController>();private closed=true;
 constructor(private readonly environment:BrowserTransportEnvironment,private readonly context:TransportContext){}
 async open(key:RequestKey,config:TransportConfig):Promise<Result<void>>{
  if(config.kind!=='http')return failure('transport_configuration','Expected HTTP profile.',false);
  try{const base=new URL(config.base_url);if(!['http:','https:'].includes(base.protocol)||base.username||base.password||base.search||base.hash)return failure('transport_url','Choose an HTTP(S) base URL without embedded credentials.',false);
   if(this.environment.origin.startsWith('https:')&&base.protocol!=='https:')return failure('mixed_content','HTTPS hosting blocks this HTTP controller. Choose an allowed hosting/origin configuration.',false);
   if(!base.pathname.endsWith('/'))base.pathname+='/';this.base=base;this.closed=false;
   // Adapter readiness only: the machine service must still establish protocol evidence.
   this.context.emit({kind:'transport_opened',key,now_ms:this.context.now_ms()});return success(undefined);
  }catch(error){return {ok:false,error:boundary_error(error,'Configure HTTP controller')};}
 }
 async request(effect:Extract<MachineEffect,{kind:'http_request'}>):Promise<void>{
  const {key}=effect;let attempted=false;
  if(this.closed||!this.base||this.controllers.size>=this.context.limits.max_queue_depth||effect.body.byteLength>this.context.limits.max_write_bytes){this.context.emit({kind:'transport_error',key,error:{code:'http_refused',message:'HTTP transport is unavailable or request bounds were exceeded.',retryable:true},delivery_state:'not_sent',now_ms:this.context.now_ms()});return;}
  const controller=new AbortController();this.controllers.add(controller);let timer=setTimeout(()=>controller.abort(),this.context.limits.write_timeout_ms);
  try{
   // Endpoint path is machine-owned. Confine origin/root even if malformed effects arrive.
   if(effect.path.includes('\\')||effect.path.includes('#')||/^[a-z]+:/i.test(effect.path)||effect.path.startsWith('//'))throw new Error('Invalid endpoint');
   const url=new URL(effect.path.replace(/^\//,''),this.base);
   if(url.origin!==this.base.origin||!url.pathname.startsWith(this.base.pathname))throw new Error('Endpoint escaped controller root');
   const headers=new Headers();for(const [name,value]of Object.entries(effect.headers)){if(!['accept','content-type'].includes(name.toLowerCase())||/[\r\n]/.test(value))throw new Error('Header not profile-approved');headers.set(name,value);}
   attempted=true;const response=await this.environment.fetch(url,{method:effect.method,headers,body:effect.method==='POST'?effect.body.slice().buffer:undefined,signal:controller.signal,mode:'cors',credentials:'omit',cache:'no-store',redirect:'error'});
   clearTimeout(timer);timer=setTimeout(()=>controller.abort(),this.context.limits.read_timeout_ms);
   if(response.type==='opaque')throw new Error('Unreadable response');
   const length=Number(response.headers.get('content-length'));if(Number.isFinite(length)&&length>this.context.limits.max_receive_bytes)throw new Error('Response byte limit');
   const body=await bounded_stream(response.body,this.context.limits.max_receive_bytes,controller.signal);if(!body.ok){this.context.emit({kind:'transport_error',key,error:body.error,delivery_state:'outcome_unknown',now_ms:this.context.now_ms()});return;}
   const exposed:Record<string,string>={};for(const name of ['content-type','content-length']){const value=response.headers.get(name);if(value)exposed[name]=value;}
   this.context.emit({kind:'transport_response',key,response:{status:response.status,headers:exposed,body:body.value,delivery_state:'sent_unacknowledged'},now_ms:this.context.now_ms()});
  }catch(error){this.context.emit({kind:'transport_error',key,error:boundary_error(error,'HTTP request; check controller CORS, origin and local-network policy'),delivery_state:attempted?'outcome_unknown':'not_sent',now_ms:this.context.now_ms()});}
  finally{clearTimeout(timer);this.controllers.delete(controller);}
 }
 async write(key:RequestKey):Promise<void>{this.context.emit({kind:'transport_error',key,error:{code:'unsupported_transport_operation',message:'HTTP requires a documented machine-service endpoint.',retryable:false},delivery_state:'not_sent',now_ms:this.context.now_ms()});}
 async close(key:RequestKey):Promise<void>{await this.dispose();this.context.emit({kind:'transport_closed',key,now_ms:this.context.now_ms()});}
 async dispose():Promise<void>{this.closed=true;for(const controller of this.controllers)controller.abort();this.controllers.clear();this.base=undefined;}
}
