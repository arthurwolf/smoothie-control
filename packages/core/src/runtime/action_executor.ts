import {validate_gesture_action} from "../input/press_recognizer";
import type {GestureAction} from "@smoothie-control/contracts";
import {failure,success,type Action,type CoreEffect,type DialogDefinition,type JsonValue,type RequestKey,type Result} from "@smoothie-control/contracts";
import type {ScreenSession} from "./screen_session.ts";
import type {BoundValue} from "../state/binding_evaluator.ts";
import {decode_intent} from "../content/actions.ts";
export interface ActionContext {readonly effects:CoreEffect[];readonly screen:ScreenSession;readonly now_ms:number;readonly transitioning:boolean;gesture(action:GestureAction):Result<void>;next_key(kind:"machine"|"plugin"|"sound"|"dialog",node_id?:string):Result<RequestKey>;navigate(target:string,mode:"push"|"replace"):Result<void>;back():Result<void>;set_state(scope:"screen"|"session",key:string,value:JsonValue):Result<void>;set_setting(key:string,value:JsonValue):Result<void>;open_dialog(key:RequestKey,dialog:DialogDefinition):Result<void>;close_dialog(id:string,result?:JsonValue):Result<void>;start_timer(timer:{key:string;delay_ms:number;repeat:boolean;then:readonly Action[]}):Result<void>;cancel_timer(key:string):Result<void>;
 /** Event-time expression evaluation (pointer, delta and normal lookups); absent outside input events. */evaluate?(text:string):BoundValue}
/** An expression that is unknown or invalid skips its action with a diagnostic instead of failing the dispatch. */
function evaluated(text:string,context:ActionContext):JsonValue|undefined{const bound:BoundValue=context.evaluate?context.evaluate(text):{known:false,reason:{code:"unknown_value",message:"Expression is not available here",retryable:false}};if(bound.known)return bound.value;context.effects.push({kind:"diagnostic",error:{...bound.reason,message:`Action skipped: ${bound.reason.message}`}});return undefined;}
/** Execute one validated action into ordered effects; never call another service. */
export function execute_action(action:Action,context:ActionContext,node_id?:string):Result<void>{
 const origin={service:"core" as const,session_id:0,screen_instance_id:context.screen.id,...(node_id?{node_id}:{})};
 // Event-time guard (section 10.9): only a known `true` runs the action; unknown or false skips it silently.
 if(action.if!==undefined){const guard=context.evaluate?context.evaluate(action.if):undefined;if(!guard||!guard.known||guard.value!==true)return success(undefined);}
 switch(action.kind){case "invoke_entry":{
  if(context.transitioning)return failure("navigation_busy","Configured entries cannot execute during lifecycle actions");
  const node=node_id?context.screen.definitions.get(node_id):undefined;
  if(node?.kind!=="list")return failure("action_unavailable","Configured entries require an active list");
  const selected=context.screen.drafts.get(node.id)??node.selected_key??node.items?.[0]?.key;
  const entry=node.items?.find(item=>item.key===selected);
  if(!validate_gesture_action(entry?.value))return failure("action_unavailable","The selected configured entry has no valid action");
  return context.gesture(entry.value);
 }
 case "gesture":if(context.transitioning)return failure("navigation_busy","Gesture actions cannot recurse through lifecycle actions");return context.gesture(action.action);
 case "navigate":if(context.transitioning)return failure("navigation_busy","Navigation cannot recurse through lifecycle actions");return context.navigate(action.target,action.mode);
 case "back":if(context.transitioning)return failure("navigation_busy","Back cannot recurse through lifecycle actions");return context.back();
 case "set_state":{if(action.value_expr===undefined)return context.set_state(action.scope,action.key,action.value);const value=evaluated(action.value_expr,context);return value===undefined?success(undefined):context.set_state(action.scope,action.key,value);}
 case "set_setting":{if(action.value_expr===undefined)return context.set_setting(action.key,action.value);const value=evaluated(action.value_expr,context);return value===undefined?success(undefined):context.set_setting(action.key,value);}
 case "machine_request":{let intent=action.intent;
  if(action.expressions){const patched:Record<string,JsonValue>={...(intent as unknown as Record<string,JsonValue>)};for(const [field,text] of Object.entries(action.expressions)){const value=evaluated(text,context);if(value===undefined)return success(undefined);patched[field]=value;}const checked=decode_intent(patched);if(!checked.ok){context.effects.push({kind:"diagnostic",error:{...checked.error,message:`Action skipped: ${checked.error.message}`}});return success(undefined);}intent=checked.value;}
  const key=context.next_key("machine",node_id);if(!key.ok)return key;context.effects.push({kind:"machine_request",key:key.value,intent,origin:{...origin,session_id:key.value.session_id}});break;}
 case "run_plugin":{const key=context.next_key("plugin",node_id);if(!key.ok)return key;context.effects.push({kind:"plugin_request",key:key.value,request:{kind:"start",plugin_id:action.plugin_id,entry:action.entry,...(action.payload!==undefined?{payload:action.payload}:{})}});break;}
 case "play_sound":{const key=context.next_key("sound",node_id);if(!key.ok)return key;context.effects.push({kind:"sound_request",key:key.value,request:{...(action.asset?{asset:action.asset}:{}),...(action.tone?{tone:action.tone}:{}),package_revision:context.screen.package_revision}});break;}
 case "show_dialog":{const key=context.next_key("dialog",node_id);if(!key.ok)return key;return context.open_dialog(key.value,action.dialog);}
 case "close_dialog":return context.close_dialog(action.dialog_id,action.result);
 case "start_timer":return context.start_timer({key:action.key,delay_ms:action.delay_ms,repeat:action.repeat===true,then:action.then??[]});
 case "cancel_timer":return context.cancel_timer(action.key);
 }return success(undefined);
}
