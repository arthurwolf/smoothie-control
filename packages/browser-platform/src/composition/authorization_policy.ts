import type { AuthorizationPort, AuthorizationDecision, HostGrantRef, Origin, MachineIntent, Result } from '@smoothie-control/contracts';
import { success, failure } from '../result';
interface Grant { readonly origin:Origin; readonly expires_at:number; readonly kinds:ReadonlySet<MachineIntent['kind']>; readonly cycle?:string; }
/** Compare the reviewed settings by value across native map serialization. */
function cycle_key(intent:MachineIntent):string|undefined{
 if(intent.kind!=='probe_cycle'||!intent.selection)return;
 const {routine,session,run,values,options}=intent.selection;
 return JSON.stringify([intent.target,routine,session,run,Object.entries(values).sort(),Object.entries(options).sort()]);
}
/** Grant objects are minted only from live host ownership, never deserialized content. */
export class BrowserAuthorizationPolicy implements AuthorizationPort {
 private grants=new Map<string,Grant>();
 constructor(private readonly random_token:()=>string){}
 /** Only a directly activated Start can outlive the ordinary command budget. */
 mint_probe(origin:Origin,intent:MachineIntent,now:number):Result<HostGrantRef>{
  const cycle=cycle_key(intent);
  if(intent.kind!=='probe_cycle'||!cycle||origin.service!=='core'||!origin.screen_instance_id||
     origin.node_id!=='probe_'+intent.target||!intent.selection?.session)
   return failure('grant_denied','Probing requires a matching panel command.',false);
  const duration=intent.target!=='start'?30000:intent.selection.routine==='fit_probe'?300000:1800000;
  const ref=this.mint(origin,['probe_cycle'],now+duration);
  if(ref.ok)this.grants.set(ref.value.token,{...this.grants.get(ref.value.token)!,cycle});
  return ref;
 }
 mint(origin:Origin,kinds:readonly MachineIntent['kind'][],expires_at:number):Result<HostGrantRef>{
  // Entropy failure must never replace a live owner's authority. Bound retries
  // so a broken entropy provider cannot stall the serialized service pump.
  for(let attempt=0;attempt<8;attempt++){
   let token:string;try{token=this.random_token();}catch{return failure('grant_entropy','Host permission could not be created. Retry explicitly.',false);}
   if(!token||this.grants.has(token))continue;
   this.grants.set(token,{origin:{...origin},kinds:new Set(kinds),expires_at});return success({session_id:origin.session_id,token});
  }
  return failure('grant_collision','Host permission identifiers could not be allocated safely.',false);
 }
 authorize(ref:HostGrantRef,origin:Origin,intent:MachineIntent,now_ms:number):Result<AuthorizationDecision>{
  const grant=this.grants.get(ref.token);
  if(intent.kind==='probe_cycle'&&(!grant?.cycle||grant.origin.node_id!==origin.node_id||grant.cycle!==cycle_key(intent)))
   return failure('grant_denied','The probe request no longer matches the panel selection.',false);
  if(!grant||ref.session_id!==origin.session_id||grant.origin.session_id!==origin.session_id||grant.origin.service!==origin.service||grant.origin.screen_instance_id!==origin.screen_instance_id||grant.origin.plugin_id!==origin.plugin_id)return failure('grant_denied','Machine request has no live matching host grant.',false);
  if(now_ms>=grant.expires_at||!grant.kinds.has(intent.kind))return success({allowed:false,reason:'This operation requires a current explicit host permission.'});
  return success({allowed:true,expires_at:grant.expires_at});
 }
 revoke(ref:HostGrantRef):void{this.grants.delete(ref.token);}
 revoke_session(service:Origin['service'],session_id:number):void{for(const [token,grant]of this.grants)if(grant.origin.service===service&&grant.origin.session_id===session_id)this.grants.delete(token);}
 revoke_all():void{this.grants.clear();}
}
