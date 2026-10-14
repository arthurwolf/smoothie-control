import type { RenderFrame, RenderNode } from '@smoothie-control/contracts';
/** Consume scene semantics; do not infer board state from presentation. */
export function apply_accessibility(element:HTMLElement,node:RenderNode):void{
 element.setAttribute('aria-label',node.a11y.label);element.setAttribute('aria-disabled',String(!node.interaction.enabled));element.setAttribute('aria-busy',String(node.interaction.busy));
 const description=[node.a11y.description,node.interaction.disabled_reason,node.interaction.error_reason,node.interaction.unknown?'Value unknown':undefined].filter(Boolean).join('. ');
 if(node.interaction.error_reason)element.setAttribute('aria-invalid','true');else element.removeAttribute('aria-invalid');
 if(description)element.setAttribute('aria-description',description);else element.removeAttribute('aria-description');
 if(node.kind==='toggle'){element.setAttribute('role','switch');element.setAttribute('aria-checked',String(node.value===true));}
 if(node.kind==='number_input'||node.kind==='progress'){if(node.min!==undefined)element.setAttribute('aria-valuemin',String(node.min));else element.removeAttribute('aria-valuemin');if(node.max!==undefined)element.setAttribute('aria-valuemax',String(node.max));else element.removeAttribute('aria-valuemax');}
 if(node.kind==='progress'){element.setAttribute('role','progressbar');if(!node.interaction.unknown&&typeof node.value==='number')element.setAttribute('aria-valuenow',String(node.value));else element.removeAttribute('aria-valuenow');}
 if(node.kind==='list')element.setAttribute('role','listbox');
 const interactive=['button','toggle','number_input','text_input','list','canvas'].includes(node.kind);
 element.tabIndex=interactive&&node.interaction.enabled&&node.interaction.focused?0:-1;
 if('disabled'in element)(element as HTMLButtonElement).disabled=!node.interaction.enabled;
 element.dataset.focused=String(node.interaction.focused);element.dataset.unknown=String(node.interaction.unknown);
}
/** Focus only the current coherent frame and avoid stealing focus from host settings. */
export function sync_focus(surface:HTMLElement,frame:RenderFrame,elements:ReadonlyMap<string,HTMLElement>):void{
 if(!frame.focus_id)return;const focused=elements.get(frame.focus_id);if(!focused||focused.tabIndex<0)return;
 const active=surface.ownerDocument.activeElement;if(active===surface||surface.contains(active))focused.focus({preventScroll:true});
}
