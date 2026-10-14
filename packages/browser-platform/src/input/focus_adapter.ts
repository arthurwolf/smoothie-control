import type { InputEvent, Result } from '@smoothie-control/contracts';
/** Native keyboard and assistive-technology focus is admitted by core's visible-node policy. */
export function bind_focus(input:{surface:HTMLElement;now_ms:()=>number;emit:(event:InputEvent)=>Result<void>}):()=>void{
 const focus=(event:FocusEvent):void=>{const target=event.target;if(!(target instanceof HTMLElement))return;const node=target.closest<HTMLElement>('[data-node-id]');if(!node||!input.surface.contains(node)||!node.dataset.nodeId)return;input.emit({kind:'focus',node_id:node.dataset.nodeId,source:'platform',timestamp:input.now_ms(),repeat:false});};
 input.surface.addEventListener('focusin',focus);return ()=>input.surface.removeEventListener('focusin',focus);
}
