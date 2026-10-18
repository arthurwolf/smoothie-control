import {failure,success,type BindingExpression,type ChangeTrigger,type JsonValue,type Limits,type NodeDefinition,type Result} from "@smoothie-control/contracts";
import {parse_binding} from "../state/binding_parser.ts";
import {dependencies} from "../state/subscriptions.ts";
import {decode_actions} from "./actions.ts";
import {Fields,freeze,is_record} from "./validation.ts";
/** Trigger expressions have no event/clock inputs: only explicit state and host snapshots can wake them. */
export function parse_trigger_expression(text:string,limits:Limits,require_dependency=false):Result<BindingExpression>{
 const parsed=parse_binding(text,limits);if(!parsed.ok)return parsed;const paths=dependencies(parsed.value);
 if(paths.some(p=>p.startsWith("time."))||require_dependency&&!paths.length)return failure("invalid_binding","Change trigger expressions require screen/session/machine/capabilities dependencies and cannot read time");
 return parsed;
}
export function decode_change_triggers(value:JsonValue|undefined,limits:Limits):Result<readonly ChangeTrigger[]>{
 if(value===undefined)return success([]);if(!Array.isArray(value)||value.length>32)return failure("limit_exceeded","on_change must contain at most 32 triggers");const ids=new Set<string>(),out:ChangeTrigger[]=[];
 for(const item of value){if(!is_record(item))return failure("invalid_content","Change trigger must be a mapping");const f=new Fields(item,"on_change",["id","watch","initial","then"]);const id=f.string("id",true)??"",watch=f.string("watch",true)??"";const initial=f.boolean("initial",false);if(ids.has(id))return failure("invalid_content",`Duplicate change trigger ${id}`);ids.add(id);if(f.error)return {ok:false,error:f.error};const parsed=parse_trigger_expression(watch,limits,true);if(!parsed.ok)return parsed;
  if(!Array.isArray(item.then))return failure("invalid_content","Change trigger then must be an array");if(item.then.length>16)return failure("limit_exceeded","Change trigger then requires at most 16 state actions");const actions=decode_actions(item.then,limits);if(!actions.ok)return actions;
  for(const action of actions.value){if(action.kind!=="set_state")return failure("permission_denied","Change triggers allow only set_state; machine operations, navigation and other effects require explicit events");for(const text of [action.if,action.value_expr])if(text!==undefined){const p=parse_trigger_expression(text,limits);if(!p.ok)return p;}}
  out.push(freeze({id,watch,...(initial?{initial:true}:{}),then:actions.value}));
 }return success(Object.freeze(out));
}
export function count_node_triggers(root:NodeDefinition):number{return (root.on_change?.length??0)+(root.children??[]).reduce((n,c)=>n+count_node_triggers(c),0);}
