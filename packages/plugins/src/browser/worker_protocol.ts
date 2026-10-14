import type { RequestKey } from '@smoothie-control/contracts';
import type { Budgets } from '../limits';
import {valid_grants,type GrantSnapshot } from '../policy';
import type { Json } from '../abi/codec';
export interface Header { protocol: 1; session_id: number; generation: number; sequence: number; key: RequestKey; }
export type ToWorker = Header & (
  { kind:'load'; bytes:ArrayBuffer; limits:Budgets; grants:GrantSnapshot; delivery_mode:'push'|'pull'; now_ms:number } |
  { kind:'call'; method:'sc_init'|'sc_on_event'|'sc_shutdown'; envelope?:Json } |
  { kind:'grants'; grants:GrantSnapshot }
);
export type FromWorker = Header & (
  { kind:'ready' } | { kind:'finished'; status:number } |
  { kind:'request'; id:number; bytes:ArrayBuffer } |
  { kind:'trapped'; message:string } | { kind:'log'; level:number; text:string; dropped:number }
);
/** Validate transport identities before inspecting any payload; no prototype-derived fields. */
export function valid_header(value:unknown):value is Header & Record<string,unknown> {
  if(value===null||typeof value!=='object'||Array.isArray(value))return false;
  const object=value as Record<string,unknown>;if(![Object.prototype,null].includes(Object.getPrototypeOf(object)))return false;
  if(!['protocol','kind','session_id','generation','sequence','key'].every(name=>Object.hasOwn(object,name)))return false;
  const key=object.key as Record<string,unknown>|undefined;
  return object.protocol===1&&typeof object.kind==='string'&&['session_id','generation','sequence'].every(name=>Number.isSafeInteger(object[name])&&(object[name] as number)>0&&(object[name] as number)<=0xffffffff)&&key!==null&&typeof key==='object'&&!Array.isArray(key)&&[Object.prototype,null].includes(Object.getPrototypeOf(key))&&['session_id','request_id'].every(name=>Object.hasOwn(key,name))&&Object.keys(key).length===2&&Number.isInteger(key.session_id)&&Number.isInteger(key.request_id)&&(key.session_id as number)>0&&(key.session_id as number)<=0xffffffff&&(key.request_id as number)>0&&(key.request_id as number)<=0xffffffff;
}
function closed_fields(value:Record<string,unknown>,fields:readonly string[]):boolean{return Object.keys(value).every(name=>['protocol','kind','session_id','generation','sequence','key',...fields].includes(name));}
/** Worker-originated messages are untrusted even with a bundled entrypoint. */
export function valid_from_worker(value:unknown,max_bytes:number):value is FromWorker {
  if(!valid_header(value))return false;
  const fields:Record<string,string[]>={ready:[],finished:['status'],trapped:['message'],log:['level','text','dropped'],request:['id','bytes']};const allowed=Object.hasOwn(fields,value.kind as string)?fields[value.kind as string]:undefined;if(!allowed||!closed_fields(value,allowed))return false;
  switch(value.kind){
    case 'ready':return true;
    case 'finished':return Number.isInteger(value.status)&&(value.status as number)>=-2147483648&&(value.status as number)<=0;
    case 'trapped':return typeof value.message==='string'&&value.message.length<=512;
    case 'log':return Number.isInteger(value.level)&&(value.level as number)>=0&&(value.level as number)<=4&&typeof value.text==='string'&&value.text.length<=1024&&Number.isSafeInteger(value.dropped)&&(value.dropped as number)>=0;
    case 'request':return Number.isInteger(value.id)&&(value.id as number)>0&&(value.id as number)<=0x7fffffff&&value.bytes instanceof ArrayBuffer&&value.bytes.byteLength<=max_bytes;
    default:return false;
  }
}

/** Validate host messages before storing module bytes, policy or an export name in the Worker. */
export function valid_to_worker(value:unknown):value is ToWorker{
 if(!valid_header(value))return false;
 if(value.kind==='grants')return closed_fields(value,['grants'])&&valid_grants(value.grants);
 if(value.kind==='load')return closed_fields(value,['bytes','limits','grants','delivery_mode','now_ms'])&&value.bytes instanceof ArrayBuffer&&value.bytes.byteLength<=524288&&value.limits!==null&&typeof value.limits==='object'&&valid_grants(value.grants)&&(value.delivery_mode==='push'||value.delivery_mode==='pull')&&typeof value.now_ms==='number'&&Number.isFinite(value.now_ms)&&value.now_ms>=0;
 return value.kind==='call'&&closed_fields(value,['method','envelope'])&&['sc_init','sc_on_event','sc_shutdown'].includes(String(value.method))&&(value.method==='sc_shutdown'||value.envelope!==undefined);
}
