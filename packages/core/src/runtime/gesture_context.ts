import type {GestureAction,JsonValue,ListItem,Limits,NodeDefinition,ScreenDefinition} from '@smoothie-control/contracts';
import {is_record} from '../content/validation';
import {configurable_items} from '../content/configurable_items';
import {gesture_action_label} from '../input/gesture_catalogue';
import {validate_gesture_action} from '../input/press_recognizer';
/** Utility templates are ordinary package content, addressed identically by all hosts. */
export const GESTURE_SCREEN_PREFIX='shared/gestures-v1/';
export function is_gesture_utility(path:string):boolean{return path.startsWith(GESTURE_SCREEN_PREFIX);}
/** Resolve a stable authored sequence without crossing sibling group boundaries. */
export function reorder_collection(focused:NodeDefinition|undefined,definitions:ReadonlyMap<string,NodeDefinition>):{node:NodeDefinition;items:readonly ListItem[]}|undefined{
 if(!focused)return undefined;
 let node=focused;
 if(node.kind==='button'){
  const parents=[...definitions.values()].filter(parent=>parent.children?.some(child=>child.id===node.id));
  if(parents.length!==1)return undefined;
  node=parents[0]!;
 }
 const items=node.kind==='list'?node.items:node.kind==='container'&&node.children?.every(child=>child.kind==='button')?node.children.map(child=>({key:child.id,text:child.text??child.a11y?.label??child.id})):undefined;
 if(!items||items.length<2||items.some(item=>!item.key)||new Set(items.map(item=>item.key)).size!==items.length)return undefined;
 return {node,items};
}
/** Build inert menu entries from the originating control. Authored extras cannot bypass action validation. */
export function context_entries(definition:ScreenDefinition,node:NodeDefinition|undefined,limits:Limits,definitions:ReadonlyMap<string,NodeDefinition>):readonly ListItem[]{
 const entries:ListItem[]=[];
 const add=(action:GestureAction):void=>{entries.push({key:action.kind,text:gesture_action_label(action),value:action as JsonValue});};
 add({kind:'item_help'});
 if(node&&['number_input','text_input','toggle','list'].includes(node.kind)){
  if(['string','number','boolean'].includes(typeof node.value))add({kind:'reset_default'});
  add({kind:'revert_edit'});
 }
 if(node?.kind==='number_input'){add({kind:'fine_coarse'});add({kind:'increment',value:node.step??1});}
 if(reorder_collection(node,definitions))add({kind:'reorder',operation:'open'});
 if(node?.kind==='list'||node?.children?.length){add({kind:'first'});add({kind:'last'});}
 const extension=definition.extensions?.['smoothie:gestures'];
 const configured=is_record(extension)?extension.context_entries:undefined;
 const extras=configured===undefined?[]:configurable_items(configured,limits)??[];
 const keys=new Set([...entries.map(entry=>entry.key),'machine_controls','gesture_help']);
 for(const entry of extras){if(entries.length>=60)break;if(!keys.has(entry.key)&&validate_gesture_action(entry.value)){entries.push(entry);keys.add(entry.key);}}
 add({kind:'machine_controls'});add({kind:'gesture_help'});
 return entries;
}

/** Serialize entries explicitly for the shared bounded session store. */
export function entry_values(entries:readonly ListItem[]):JsonValue{return entries.map(entry=>({key:entry.key,text:entry.text,...(entry.value!==undefined?{value:entry.value}:{})}));}
