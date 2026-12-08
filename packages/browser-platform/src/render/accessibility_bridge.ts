import type { RenderFrame, RenderNode } from '@smoothie-control/contracts';
import { is_interactive } from '@smoothie-control/core';
const CHECKED_ROLES=new Set(['switch','checkbox','radio','menuitemcheckbox','menuitemradio']);
const RANGE_ROLES=new Set(['progressbar','meter','slider','spinbutton','scrollbar']);
const SELECTED_ROLES=new Set(['tab','option','treeitem','gridcell']);
/** Role precedence: an authored `a11y.role` is never overridden; otherwise the kind (and the core's interactive flag for surfaces) decides. */
function role_of(node:RenderNode):string|undefined{
 if(node.a11y.role)return node.a11y.role;
 switch(node.kind){
  case 'icon':case 'image':return 'img';
  case 'toggle':return 'switch';
  case 'progress':return 'progressbar';
  case 'list':return 'listbox';
  case 'canvas':case 'svg':return is_interactive(node)?'group':'img';
  default:return undefined;
 }
}
const set_or_remove=(element:HTMLElement,name:string,value:string|undefined):void=>{if(value===undefined)element.removeAttribute(name);else element.setAttribute(name,value);};
/** Consume scene semantics; do not infer board state from presentation. */
export function apply_accessibility(element:HTMLElement,node:RenderNode):void{
 // Engine decorations (key hints, scroll indicators) are presentation only: hidden from assistive technology.
 if(node.decoration){element.setAttribute('aria-hidden','true');element.removeAttribute('role');element.removeAttribute('aria-label');return;}
 const role=role_of(node);set_or_remove(element,'role',role);
 element.setAttribute('aria-label',node.a11y.label);element.setAttribute('aria-disabled',String(!node.interaction.enabled));element.setAttribute('aria-busy',String(node.interaction.busy));
 const description=[node.a11y.description,node.interaction.disabled_reason,node.interaction.error_reason,node.interaction.unknown?'Value unknown':undefined].filter(Boolean).join('. ');
 if(node.interaction.error_reason)element.setAttribute('aria-invalid','true');else element.removeAttribute('aria-invalid');
 if(description)element.setAttribute('aria-description',description);else element.removeAttribute('aria-description');
 set_or_remove(element,'aria-checked',role!==undefined&&CHECKED_ROLES.has(role)?String(node.value===true):undefined);
 set_or_remove(element,'aria-selected',role!==undefined&&SELECTED_ROLES.has(role)?String(node.value===true):undefined);
 const ranged=node.kind==='number_input'||node.kind==='progress'||role!==undefined&&RANGE_ROLES.has(role);
 set_or_remove(element,'aria-valuemin',ranged&&node.min!==undefined?String(node.min):undefined);
 set_or_remove(element,'aria-valuemax',ranged&&node.max!==undefined?String(node.max):undefined);
 set_or_remove(element,'aria-valuenow',role!==undefined&&RANGE_ROLES.has(role)&&!node.interaction.unknown&&typeof node.value==='number'?String(node.value):undefined);
 element.tabIndex=is_interactive(node)&&node.interaction.enabled&&node.interaction.focused?0:-1;
 if('disabled'in element)(element as HTMLButtonElement).disabled=!node.interaction.enabled;
 element.dataset.focused=String(node.interaction.focused);element.dataset.unknown=String(node.interaction.unknown);
}
/** Focus only the current coherent frame and avoid stealing focus from host settings. */
export function sync_focus(surface:HTMLElement,frame:RenderFrame,elements:ReadonlyMap<string,HTMLElement>,had_focus:boolean):void{
 const document=surface.ownerDocument;
 const active=document.activeElement;
 const focus_lost_during_paint=had_focus&&active===document.body;
 if(!focus_lost_during_paint&&!surface.contains(active))return;
 const focused=frame.focus_id?elements.get(frame.focus_id):undefined;
 if(focused&&focused.tabIndex>=0)focused.focus({preventScroll:true});
 else if(focus_lost_during_paint)surface.focus({preventScroll:true});
}
