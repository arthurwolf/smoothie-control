import type {Limits,NodeDefinition,ScreenDefinition,Viewport} from "@smoothie-control/contracts";
import {parse_binding} from "../state/binding_parser.ts";
import {evaluate_binding,type BindingSnapshot} from "../state/binding_evaluator.ts";
/** One winner only: greater priority, then first declaration. Conditions use the current coherent state. */
export function select_root(screen:ScreenDefinition,v:Viewport,snapshot?:BindingSnapshot,limits?:Limits):NodeDefinition{
 let root=screen.root,priority=-Infinity;
 for(const variant of screen.variants??[]){
  if(variant.min_width!==undefined&&v.width<variant.min_width||variant.max_width!==undefined&&v.width>variant.max_width||variant.min_height!==undefined&&v.height<variant.min_height||variant.max_height!==undefined&&v.height>variant.max_height||variant.shape!==undefined&&v.shape!==variant.shape||variant.density!==undefined&&v.density!==variant.density)continue;
  if(variant.when!==undefined){if(!snapshot||!limits)continue;const parsed=parse_binding(variant.when,limits);if(!parsed.ok)continue;const condition=evaluate_binding(parsed.value,snapshot,limits);if(!condition.known||condition.value!==true)continue;}
  if((variant.priority??0)>priority){root=variant.root;priority=variant.priority??0;}
 }
 return root;
}
