import type { InputEvent, Result } from '@smoothie-control/contracts';
/** Native keyboard and assistive-technology focus is admitted by core's visible-node policy. */
export function bind_focus(input:{surface:HTMLElement;now_ms:()=>number;emit:(event:InputEvent)=>Result<void>}):()=>void{
 const focus=(event:FocusEvent):void=>{
  const target=event.target;
  if(!(target instanceof HTMLElement))return;
  const node=target.closest<HTMLElement>('[data-node-id]');
  if(!node||!input.surface.contains(node)||!node.dataset.nodeId)return;
  // Painting already accepted focus can raise focusin. Sending it back as a new
  // explicit focus request would reveal the node again and move the scroll window.
  if(node.dataset.focused==='true')return;
  input.emit({kind:'focus',node_id:node.dataset.nodeId,source:'platform',timestamp:input.now_ms(),repeat:false});
 };
 input.surface.addEventListener('focusin',focus);return ()=>input.surface.removeEventListener('focusin',focus);
}
