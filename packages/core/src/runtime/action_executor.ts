import {failure,success,type Action,type CoreEffect,type DialogDefinition,type JsonValue,type RequestKey,type Result} from "@smoothie-control/contracts";
import type {ScreenSession} from "./screen_session.ts";
export interface ActionContext {readonly effects:CoreEffect[];readonly screen:ScreenSession;readonly now_ms:number;readonly transitioning:boolean;next_key(kind:"machine"|"plugin"|"sound"|"dialog",node_id?:string):Result<RequestKey>;navigate(target:string,mode:"push"|"replace"):Result<void>;back():Result<void>;set_state(scope:"screen"|"session",key:string,value:JsonValue):Result<void>;open_dialog(key:RequestKey,dialog:DialogDefinition):Result<void>;close_dialog(id:string,result?:JsonValue):Result<void>}
/** Execute one validated action into ordered effects; never call another service. */
export function execute_action(action:Action,context:ActionContext,node_id?:string):Result<void>{
 const origin={service:"core" as const,session_id:0,screen_instance_id:context.screen.id,...(node_id?{node_id}:{})};
 switch(action.kind){case "navigate":if(context.transitioning)return failure("navigation_busy","Navigation cannot recurse through lifecycle actions");return context.navigate(action.target,action.mode);
 case "back":if(context.transitioning)return failure("navigation_busy","Back cannot recurse through lifecycle actions");return context.back();
 case "set_state":return context.set_state(action.scope,action.key,action.value);
 case "machine_request":{const key=context.next_key("machine",node_id);if(!key.ok)return key;context.effects.push({kind:"machine_request",key:key.value,intent:action.intent,origin:{...origin,session_id:key.value.session_id}});break;}
 case "run_plugin":{const key=context.next_key("plugin",node_id);if(!key.ok)return key;context.effects.push({kind:"plugin_request",key:key.value,request:{kind:"start",plugin_id:action.plugin_id,entry:action.entry,...(action.payload!==undefined?{payload:action.payload}:{})}});break;}
 case "play_sound":{const key=context.next_key("sound",node_id);if(!key.ok)return key;context.effects.push({kind:"sound_request",key:key.value,request:{...(action.asset?{asset:action.asset}:{}),...(action.tone?{tone:action.tone}:{}),package_revision:context.screen.package_revision}});break;}
 case "show_dialog":{const key=context.next_key("dialog",node_id);if(!key.ok)return key;return context.open_dialog(key.value,action.dialog);}
 case "close_dialog":return context.close_dialog(action.dialog_id,action.result);
 }return success(undefined);
}
