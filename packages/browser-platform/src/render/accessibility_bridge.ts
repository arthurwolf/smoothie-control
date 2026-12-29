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
const set_or_remove=(element:HTMLElement,name:string,value:string|undefined):void=>{if(element.getAttribute(name)===(value??null))return;if(value===undefined)element.removeAttribute(name);else element.setAttribute(name,value);};
/** Consume scene semantics; do not infer board state from presentation. */
export function apply_accessibility(element:HTMLElement,node:RenderNode):void{
 // Engine decorations (key hints, scroll indicators) are presentation only: hidden from assistive technology.
 set_or_remove(element,'aria-hidden',node.decoration?'true':undefined);
 if(node.decoration){
  for(const name of ['role','aria-label','aria-disabled','aria-busy','aria-invalid','aria-description','aria-checked','aria-selected','aria-valuemin','aria-valuemax','aria-valuenow','tabindex','data-focused','data-unknown'])
   set_or_remove(element,name,undefined);
  return;
 }
 const role=role_of(node);set_or_remove(element,'role',role);
 set_or_remove(element,'aria-label',node.a11y.label);
 set_or_remove(element,'aria-disabled',String(!node.interaction.enabled));
 set_or_remove(element,'aria-busy',String(node.interaction.busy));
 const description=[node.a11y.description,node.interaction.disabled_reason,node.interaction.error_reason,node.interaction.unknown?'Value unknown':undefined].filter(Boolean).join('. ');
 set_or_remove(element,'aria-invalid',node.interaction.error_reason?'true':undefined);
 set_or_remove(element,'aria-description',description||undefined);
 set_or_remove(element,'aria-checked',role!==undefined&&CHECKED_ROLES.has(role)?String(node.value===true):undefined);
 set_or_remove(element,'aria-selected',role!==undefined&&SELECTED_ROLES.has(role)?String(node.value===true):undefined);
 const ranged=node.kind==='number_input'||node.kind==='progress'||role!==undefined&&RANGE_ROLES.has(role);
 set_or_remove(element,'aria-valuemin',ranged&&node.min!==undefined?String(node.min):undefined);
 set_or_remove(element,'aria-valuemax',ranged&&node.max!==undefined?String(node.max):undefined);
 set_or_remove(element,'aria-valuenow',role!==undefined&&RANGE_ROLES.has(role)&&!node.interaction.unknown&&typeof node.value==='number'?String(node.value):undefined);
 apply_focus(element,node);
 if('disabled'in element&&element.disabled===node.interaction.enabled)(element as HTMLButtonElement).disabled=!node.interaction.enabled;
 set_or_remove(element,'data-unknown',String(node.interaction.unknown));
}

/** A focus-only update changes two attributes. Leave the description,
 * accessible role, current value and availability untouched. */
export function apply_focus(element:HTMLElement,node:RenderNode):void{
 if(node.decoration)return;
 set_or_remove(element,'tabindex',node.interaction.focused&&node.interaction.enabled&&is_interactive(node)?'0':'-1');
 set_or_remove(element,'data-focused',String(node.interaction.focused));
}
/** Focus only the current coherent frame and avoid stealing focus from host settings. */
export function sync_focus(surface:HTMLElement,frame:RenderFrame,elements:ReadonlyMap<string,{readonly element:HTMLElement}>,had_focus:boolean):void{
 const document=surface.ownerDocument;
 const active=document.activeElement;
 // One tab stop per panel. Fall back to the surface when no control owns focus.
 const focused=frame.focus_id?elements.get(frame.focus_id)?.element:undefined;
 const surface_tab_index=focused&&focused.tabIndex>=0?-1:0;
 if(surface.tabIndex!==surface_tab_index)surface.tabIndex=surface_tab_index;
 const focus_lost_during_paint=had_focus&&active===document.body;
 if(!focus_lost_during_paint&&!surface.contains(active))return;
 if(focused&&focused!==active&&focused.tabIndex>=0)focused.focus({preventScroll:true});
 else if(focus_lost_during_paint)surface.focus({preventScroll:true});
}
