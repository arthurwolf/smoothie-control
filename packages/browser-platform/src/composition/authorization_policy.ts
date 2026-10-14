import type { AuthorizationPort, AuthorizationDecision, HostGrantRef, Origin, MachineIntent, Result } from '@smoothie-control/contracts';
import { success, failure } from '../result';
interface Grant { readonly origin:Origin; readonly expires_at:number; readonly kinds:ReadonlySet<MachineIntent['kind']>; }
/** Grant objects are minted only from live host ownership, never deserialized content. */
export class BrowserAuthorizationPolicy implements AuthorizationPort {
 private grants=new Map<string,Grant>();
 constructor(private readonly random_token:()=>string){}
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
  if(!grant||ref.session_id!==origin.session_id||grant.origin.session_id!==origin.session_id||grant.origin.service!==origin.service||grant.origin.screen_instance_id!==origin.screen_instance_id||grant.origin.plugin_id!==origin.plugin_id)return failure('grant_denied','Machine request has no live matching host grant.',false);
  if(now_ms>=grant.expires_at||!grant.kinds.has(intent.kind))return success({allowed:false,reason:'This operation requires a current explicit host permission.'});
  return success({allowed:true,expires_at:grant.expires_at});
 }
 revoke(ref:HostGrantRef):void{this.grants.delete(ref.token);}
 revoke_session(service:Origin['service'],session_id:number):void{for(const [token,grant]of this.grants)if(grant.origin.service===service&&grant.origin.session_id===session_id)this.grants.delete(token);}
 revoke_all():void{this.grants.clear();}
}
