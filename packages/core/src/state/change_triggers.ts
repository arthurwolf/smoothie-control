import {type ChangeTrigger,type JsonValue,type Limits,type NodeDefinition,type Result,type ScError,type ScreenDefinition,type Viewport} from "@smoothie-control/contracts";
import {parse_trigger_expression} from "../content/change_triggers.ts";
import {select_root} from "../layout/variants.ts";
import {evaluate_binding,equal_value,type BindingSnapshot,type BoundValue} from "./binding_evaluator.ts";
import {parse_binding} from "./binding_parser.ts";
import {dependencies} from "./subscriptions.ts";
interface Observation {readonly dependencies:readonly BoundValue[];readonly value:BoundValue}
interface Entry {readonly key:string;readonly owner:string;readonly trigger:ChangeTrigger}
/** Transaction-local cloning preserves covered-screen baselines without sharing mutable maps. */
export class ChangeTriggerState {
 readonly observations=new Map<string,Observation>();quarantined=false;selected_root?:NodeDefinition;
 clone():ChangeTriggerState{const state=new ChangeTriggerState();state.quarantined=this.quarantined;state.selected_root=this.selected_root;for(const [key,value] of this.observations)state.observations.set(key,value);return state;}
}
const equal_bound=(a:BoundValue,b:BoundValue):boolean=>a.known?b.known&&equal_value(a.value,b.value):!b.known;
export interface ChangeTriggerArguments {
 readonly state:ChangeTriggerState;readonly definition:ScreenDefinition;readonly viewport:Viewport;readonly limits:Limits;
 snapshot():BindingSnapshot;write(scope:"screen"|"session",key:string,value:JsonValue):Result<void>;reserve_action():boolean;diagnostic(error:ScError):void;
}
/** Screen declarations precede visible selected-tree preorder; binding visibility overrides visible_when exactly as rendering does. */
function collect(args:ChangeTriggerArguments,snapshot:BindingSnapshot):Entry[]{
 const out:Entry[]=[];const add=(owner:string,triggers:readonly ChangeTrigger[])=>{for(const trigger of triggers)out.push({key:JSON.stringify([owner==="$screen"?"screen":"node",owner,trigger.id]),owner,trigger});};
 add("$screen",args.definition.on_change??[]);
 const visible=(text:string):boolean=>{const parsed=parse_binding(text,args.limits);if(!parsed.ok)return false;const value=evaluate_binding(parsed.value,snapshot,args.limits);return value.known&&value.value===true;};
 const walk=(node:NodeDefinition):void=>{let shown=node.visible_when===undefined||visible(node.visible_when);if(node.bindings?.visible!==undefined)shown=visible(node.bindings.visible);if(!shown)return;add(`node:${node.id}`,node.on_change??[]);for(const child of node.children??[])walk(child);};
 walk(select_root(args.definition,args.viewport,snapshot,args.limits));return out;
}
/** Bounded synchronous settlement: callbacks can only assign local state, never emit machine effects. */
export function settle_change_triggers(args:ChangeTriggerArguments):void{
 if(args.state.quarantined)return;let evaluations=0,firings=0,actions=0,waves=0;let active:Entry|undefined;
 const quarantine=(code:string,reason:string):void=>{args.state.quarantined=true;const t=active?.trigger;args.diagnostic({code,retryable:false,message:`Change triggers quarantined on screen ${args.definition.id}, owner ${active?.owner??"$screen"}, trigger ${t?.id??"?"}, watch ${t?.watch??"?"}: ${reason}. waves=${waves}, evaluations=${evaluations}, firings=${firings}, actions=${actions}. Break possible feedback cycles or reduce work; replace the screen to reset.`,details:{screen:args.definition.id,owner:active?.owner??"$screen",trigger:t?.id??"?",watch:t?.watch??"?",waves,evaluations,firings,actions}});};
 const evaluate=(text:string,snapshot:BindingSnapshot,watch=false):BoundValue=>{const parsed=parse_trigger_expression(text,args.limits,watch);return parsed.ok?evaluate_binding(parsed.value,snapshot,args.limits):{known:false,reason:parsed.error};};
 for(;;){waves++;const snapshot=args.snapshot(),selected_root=select_root(args.definition,args.viewport,snapshot,args.limits);if(args.state.selected_root!==selected_root){for(const key of args.state.observations.keys())if(key.startsWith('["node",'))args.state.observations.delete(key);args.state.selected_root=selected_root;}const entries=collect(args,snapshot),keys=new Set(entries.map(e=>e.key));for(const key of args.state.observations.keys())if(!keys.has(key))args.state.observations.delete(key);if(entries.length>32){active=entries[32];quarantine("trigger_error","More than 32 active triggers");return;}const queue:Entry[]=[];
  for(const entry of entries){active=entry;const parsed=parse_trigger_expression(entry.trigger.watch,args.limits,true);if(!parsed.ok){quarantine("trigger_error",parsed.error.message);return;}const deps=dependencies(parsed.value).map(path=>evaluate_binding({kind:"lookup",path:path.split(".")},snapshot,args.limits));const previous=args.state.observations.get(entry.key);if(previous&&deps.length===previous.dependencies.length&&deps.every((value,i)=>equal_bound(value,previous.dependencies[i]!)))continue;
   if(evaluations>=128){quarantine("trigger_budget_exceeded","128 watch evaluations exhausted");return;}evaluations++;const value=evaluate_binding(parsed.value,snapshot,args.limits);args.state.observations.set(entry.key,{dependencies:deps,value});if(previous?!equal_bound(value,previous.value):entry.trigger.initial===true)queue.push(entry);
  }
  if(!queue.length)return;
  for(const entry of queue){active=entry;const live=collect(args,args.snapshot());const live_keys=new Set(live.map(e=>e.key));for(const key of args.state.observations.keys())if(!live_keys.has(key))args.state.observations.delete(key);if(!live.some(candidate=>candidate.key===entry.key&&candidate.trigger===entry.trigger)||!args.state.observations.has(entry.key)||entry.owner!=="$screen"&&select_root(args.definition,args.viewport,args.snapshot(),args.limits)!==selected_root)continue;if(firings>=64){quarantine("trigger_budget_exceeded","64 firings exhausted");return;}firings++;
   if(entry.trigger.then.length>16){quarantine("trigger_error","Trigger exceeds 16 state actions");return;}
   for(const action of entry.trigger.then){if(entry.owner!=="$screen"&&(select_root(args.definition,args.viewport,args.snapshot(),args.limits)!==selected_root||!collect(args,args.snapshot()).some(candidate=>candidate.key===entry.key&&candidate.trigger===entry.trigger)))break;if(action.kind!=="set_state"){quarantine("trigger_error","Only set_state actions are permitted");return;}if(actions>=128||!args.reserve_action()){quarantine("trigger_budget_exceeded","Trigger or dispatch action budget exhausted");return;}actions++;
    if(action.if!==undefined){const parsed_condition=parse_trigger_expression(action.if,args.limits);if(!parsed_condition.ok){quarantine("trigger_error",parsed_condition.error.message);return;}const condition=evaluate_binding(parsed_condition.value,args.snapshot(),args.limits);if(!condition.known||condition.value!==true)continue;}
    const value=action.value_expr===undefined?{known:true as const,value:action.value}:evaluate(action.value_expr,args.snapshot());if(!value.known){quarantine("trigger_error",`State value expression is unknown: ${value.reason.message}`);return;}const written=args.write(action.scope,action.key,value.value);if(!written.ok){quarantine("trigger_error",written.error.message);return;}
   }
  }
  if(waves>=16){quarantine("trigger_budget_exceeded","16 cascading waves exhausted before convergence could be observed");return;}
 }
}
