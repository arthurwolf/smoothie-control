import {Json,parse_utf8,stringify,valid_utf8} from './json';
import './abort';
export {Json} from './json';
@external('smoothie_control_v1','host_request') declare function host_request(ptr:u32,len:u32):i32;
@external('smoothie_control_v1','host_read_event') declare function host_read_event(ptr:u32,capacity:u32):i32;
@external('smoothie_control_v1','host_log') declare function host_log(level:u32,ptr:u32,len:u32):i32;
@external('smoothie_control_v1','host_now_ms') declare function host_now_ms():f64;
export enum Status {Invalid=-1,Small=-2,Unsupported=-3,Denied=-4,Exhausted=-5,State=-6,Identity=-7,Retired=-8,Unavailable=-9,Internal=-10}
export class HostError {constructor(public code:string,public message:string,public retryable:bool,public details:Json|null){}}
export class Terminal {
 constructor(public request_id:u32,public status:i32,public envelope:Json|null){}
 is_success():bool{if(this.status<0||this.envelope===null)return false;const ok=this.envelope!.get('ok');return ok!==null&&ok!.kind==1&&ok!.boolean;}
 result():Json|null{return this.is_success()?this.envelope!.get('result'):null;}
 error():HostError|null{if(this.envelope===null||this.is_success())return null;const error=this.envelope!.get('error');if(error===null)return null;const code=error!.get('code'),message=error!.get('message'),retryable=error!.get('retryable');if(code===null||message===null||retryable===null)return null;return new HostError(code!.text,message!.text,retryable!.boolean,error!.get('details'));}
}
export abstract class Application {
 abstract initialize(initialization:Json):i32;
 abstract event(event:Json):i32;
 abstract completed(result:Terminal):void;
 abstract shutdown():i32;
}
// All managed state is initialized by exports. The finalizer moves any compiler runtime start into guarded exports.
let app:Application|null=null;
let allocations:Map<u32,ArrayBuffer>|null=null;
let pending:Set<u32>|null=null;
let capabilities:Set<string>|null=null;
let authorization_active:bool=true,last_sequence:f64=0;
let active:bool=false,pull:bool=false,entered:bool=false;
let event_budget:i32=8;
/** Application source calls this from its own explicit initialization hook, never a host import. */
export function set_application(application:Application):void{if(app!==null)unreachable();app=application;}
export function sc_abi_version():i32{return 1;}
export function sc_alloc(size:u32):u32{
 if(size==0||size>65536)return 0;if(allocations===null)allocations=new Map<u32,ArrayBuffer>();const table=allocations!;if(table.size>=32)return 0;
 const buffer=new ArrayBuffer(size);const ptr=<u32>changetype<usize>(buffer);__pin(ptr);table.set(ptr,buffer);return ptr;
}
export function sc_free(ptr:u32,size:u32):void{
 if(allocations===null)return;const table=allocations!;if(!table.has(ptr))return;const bytes=table.get(ptr);if(<u32>bytes.byteLength!=size)return;table.delete(ptr);__unpin(ptr);
}
export function has_capability(name:string):bool{return active&&authorization_active&&capabilities!==null&&capabilities!.has(name);}
export function now_ms():f64{return host_now_ms();}
export function log(level:u32,text:string):i32{if(level>4)return -1;const bytes=String.UTF8.encode(text,false);if(bytes.byteLength>1024)return -5;return host_log(level,<u32>changetype<usize>(bytes),bytes.byteLength);}
/** Positive IDs mean local acceptance. Completion arrives in Application.completed. */
export function request(operation:string,payload:Json):i32{
 if(!active||pending===null)return -8;if(pending!.size>=32)return -5;
 if(operation!='scene.present'&&operation!='navigation.request'&&operation!='dialog.open'&&operation!='dialog.close'&&operation!='state.get'&&operation!='state.set'&&operation!='machine.request'&&operation!='sound.play'&&operation!='asset.read'&&operation!='lifecycle.finish')return -3;
 if(payload.kind!=5)return -1;const envelope=Json.map().set('abi_version',Json.num(1)).set('request_id',Json.num(0)).set('operation',Json.str(operation)).set('payload',payload);
 const bytes=String.UTF8.encode(stringify(envelope),false);if(bytes.byteLength>65536)return -5;const id=host_request(<u32>changetype<usize>(bytes),bytes.byteLength);if(id>0){if(pending!.has(<u32>id))return -7;pending!.add(<u32>id);}return id;
}
export function scene_present(screen:Json):i32{return request('scene.present',Json.map().set('screen',screen));}
export function navigate(target:string,replace:bool=false):i32{return request('navigation.request',Json.map().set('action',Json.map().set('kind',Json.str('navigate')).set('target',Json.str(target)).set('mode',Json.str(replace?'replace':'push'))));}
export function back():i32{return request('navigation.request',Json.map().set('action',Json.map().set('kind',Json.str('back'))));}
export function dialog_open(dialog:Json):i32{return request('dialog.open',Json.map().set('dialog',dialog));}
export function dialog_close(id:string,result:Json|null=null):i32{const payload=Json.map().set('dialog_id',Json.str(id));if(result!==null)payload.set('result',result!);return request('dialog.close',payload);}
export function state_get(key:string):i32{return request('state.get',Json.map().set('key',Json.str(key)));}
export function state_set(key:string,value:Json):i32{return request('state.set',Json.map().set('key',Json.str(key)).set('value',value));}
export function machine_request(intent:Json):i32{return request('machine.request',Json.map().set('intent',intent));}
export function sound_asset(path:string):i32{return request('sound.play',Json.map().set('asset',Json.str(path)));}
export function sound_tone(frequency_hz:f64,duration_ms:u32):i32{if(!isFinite(frequency_hz)||frequency_hz<20||frequency_hz>20000||duration_ms<1||duration_ms>10000)return -1;return request('sound.play',Json.map().set('tone',Json.map().set('frequency_hz',Json.num(frequency_hz)).set('duration_ms',Json.num(duration_ms))));}
export function asset_read(path:string,offset:u32,length:u32,utf8:bool=false):i32{if(length==0||length>1024)return -1;return request('asset.read',Json.map().set('path',Json.str(path)).set('offset',Json.num(offset)).set('length',Json.num(length)).set('encoding',Json.str(utf8?'utf8':'bytes')));}
export function finish(result:Json|null=null):i32{const payload=Json.map();if(result!==null)payload.set('result',result!);return request('lifecycle.finish',payload);}
/** Consumer sc_init wrapper registers its Application before invoking this SDK initializer. */
export function sc_init(ptr:u32,len:u32):i32{
 if(active||entered)return -6;const parsed=parse_utf8(ptr,len);if(parsed.status<0||parsed.value===null)return parsed.status;const init=parsed.value!;
 const version=init.get('abi_version'),mode=init.get('delivery_mode'),caps=init.get('capabilities');if(version===null||version!.number!=1||mode===null||caps===null||caps!.kind!=4)return -1;
 if(mode!.text!='push'&&mode!.text!='pull')return -1;pull=mode!.text=='pull';pending=new Set<u32>();capabilities=new Set<string>();for(let n=0;n<caps!.array.length;n++){const c=caps!.array[n];if(c.kind!=3)return -1;capabilities!.add(c.text);}
 const limits=init.get('limits');if(limits!==null){const count=limits!.get('calls_per_turn');if(count!==null&&count!.number>=1)event_budget=<i32>Math.min(32,count!.number);}
 if(app===null)return -9;active=true;entered=true;const status=app!.initialize(init);entered=false;if(status!=0){const failure=status<0?status:-1;sc_shutdown();return failure;}return 0;
}
function receive(ptr:u32,len:u32):i32{
 const parsed=parse_utf8(ptr,len);if(parsed.status<0||parsed.value===null)return parsed.status;const envelope=parsed.value!;const version=envelope.get('abi_version'),id=envelope.get('request_id');if(version===null||version!.number!=1||id===null||id!.kind!=2||id!.number<0||id!.number>2147483647||Math.floor(id!.number)!=id!.number)return -1;
 if(id!.number>0){const request_id=<u32>id!.number;if(pending===null||!pending!.has(request_id))return -7;const ok=envelope.get('ok');if(ok===null||ok!.kind!=1||envelope.object.size!=4)return -1;if((envelope.get('result')!==null)!=ok!.boolean||(envelope.get('error')!==null)==ok!.boolean)return -1;if(!ok!.boolean){const error=envelope.get('error');if(error===null||error!.kind!=5)return -1;const code=error!.get('code'),message=error!.get('message'),retryable=error!.get('retryable');if(code===null||code!.kind!=3||message===null||message!.kind!=3||retryable===null||retryable!.kind!=1)return -1;}pending!.delete(request_id);app!.completed(new Terminal(request_id,0,envelope));return 0;}
 const name=envelope.get('event'),payload=envelope.get('payload'),sequence=envelope.get('sequence');if(name===null||name!.kind!=3||payload===null||sequence===null||envelope.object.size!=5)return -1;
 if(sequence!.kind!=2||sequence!.number<=last_sequence||sequence!.number>4294967295||Math.floor(sequence!.number)!=sequence!.number)return -7;last_sequence=sequence!.number;
 if(name!.text=='capabilities_changed'){const caps=payload!.get('capabilities'),enabled=payload!.get('active');if(caps===null||caps!.kind!=4||enabled===null||enabled!.kind!=1)return -1;capabilities!.clear();for(let n=0;n<caps!.array.length;n++){if(caps!.array[n].kind!=3)return -1;capabilities!.add(caps!.array[n].text);}authorization_active=enabled!.boolean;}
 return app!.event(envelope);
}
export function sc_on_event(ptr:u32,len:u32):i32{
 if(!active||entered||app===null)return -6;entered=true;let status:i32=0;
 if(!pull)status=ptr==0||len==0?-1:receive(ptr,len);
 else if(ptr!=0||len!=0)status=-1;
 else for(let n=0;n<event_budget;n++){const size=host_read_event(0,0);if(size<=0){status=size;break;}if(size>65536){status=-5;break;}const buffer=sc_alloc(size);if(buffer==0){status=-5;break;}const read=host_read_event(buffer,size);status=read>0?receive(buffer,read):read;sc_free(buffer,size);if(status<0)break;}
 entered=false;return status;
}
export function sc_shutdown():i32{
 if(entered)return -6;active=false;entered=true;if(pending!==null){const ids=pending!.values();pending!.clear();for(let n=0;n<ids.length;n++)if(app!==null)app!.completed(new Terminal(ids[n],-8,null));}const status=app===null?0:app!.shutdown();app=null;pending=null;capabilities=null;entered=false;return status<=0?status:-1;
}
