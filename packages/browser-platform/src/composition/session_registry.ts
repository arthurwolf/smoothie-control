import type { RequestKey, Result } from '@smoothie-control/contracts';
import { success, failure } from '../result';
export type ServiceKind='core'|'plugin'|'machine'|'package'|'platform';
export interface RouteRecord { readonly service_kind:ServiceKind; readonly origin_key:RequestKey; readonly child_key:RequestKey; readonly session_generation:number; readonly child_service:ServiceKind; readonly plugin_session_id?:number; terminal:boolean; }
export function key_id(key:RequestKey):string{return `${key.session_id}:${key.request_id}`;}
/** Separate child IDs prevent cross-service numeric collisions and duplicate completions. */
export class SessionRegistry {
 constructor(private readonly max_routes=256){}
 private next_request=1; private generation=1; private routes=new Map<string,RouteRecord>(); private cleanup=new Map<string,()=>void>();
 allocate():Result<RequestKey>{if(this.next_request>0xffffffff)return failure('request_exhausted','Browser request identifiers exhausted.',false);return success({session_id:this.generation,request_id:this.next_request++});}
 route(source:ServiceKind,key:RequestKey,child:ServiceKind,plugin_session_id?:number):Result<RequestKey>{
  if(this.routes.size>=this.max_routes)return failure('route_limit','Browser request routing capacity exceeded.');
  const allocated=this.allocate();if(!allocated.ok)return allocated;
  this.routes.set(child+':'+key_id(allocated.value),{service_kind:source,origin_key:key,child_key:allocated.value,child_service:child,session_generation:this.generation,terminal:false,...(plugin_session_id===undefined?{}:{plugin_session_id})});return allocated;
 }
 /** Correlate a core-allocated modal key without substituting service-owned IDs. */
 attach(source:ServiceKind,key:RequestKey,child:ServiceKind,child_key:RequestKey,plugin_session_id?:number):Result<void>{if(this.routes.size>=this.max_routes)return failure('route_limit','Browser request routing capacity exceeded.');const id=child+':'+key_id(child_key);if(this.routes.has(id))return failure('request_collision','A child key is already owned.',false);this.routes.set(id,{service_kind:source,origin_key:key,child_key,child_service:child,session_generation:this.generation,terminal:false,...(plugin_session_id===undefined?{}:{plugin_session_id})});return success(undefined);}
 settle(child:ServiceKind,key:RequestKey):RouteRecord|undefined{const id=child+':'+key_id(key);const route=this.routes.get(id);if(!route||route.terminal)return undefined;route.terminal=true;this.routes.delete(id);this.release(child,key);return route;}
 own(service:ServiceKind,key:RequestKey,release:()=>void):void{this.release(service,key);this.cleanup.set(service+':'+key_id(key),release);}
 release(service:ServiceKind,key:RequestKey):void{const id=service+':'+key_id(key);const release=this.cleanup.get(id);this.cleanup.delete(id);release?.();}
 cancel_origin(service:ServiceKind,key:RequestKey):readonly RouteRecord[]{const cancelled:RouteRecord[]=[];for(const [id,route] of this.routes){if(route.service_kind!==service||key_id(route.origin_key)!==key_id(key))continue;route.terminal=true;this.routes.delete(id);this.release(route.child_service,route.child_key);cancelled.push(route);}return cancelled;}
 retire_plugin(session_id:number):readonly RouteRecord[]{const retired:RouteRecord[]=[];for(const [id,route]of this.routes){if(route.plugin_session_id!==session_id)continue;route.terminal=true;this.routes.delete(id);this.release(route.child_service,route.child_key);retired.push(route);}return retired;}
 dispose():void{
  const releases=[...this.cleanup.values()];this.cleanup.clear();this.routes.clear();this.generation++;
  let failed=false;let first_error:unknown;
  for(const release of releases){try{release();}catch(error){if(!failed){failed=true;first_error=error;}}}
  // Retire all ownership before reporting a cleanup failure; a second dispose
  // must never repeat a callback that already ran, including a throwing one.
  if(failed)throw first_error;
 }
}
