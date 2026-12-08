import type { InputEvent, RenderFrame, Result } from '@smoothie-control/contracts';
import { is_interactive } from '@smoothie-control/core';
/** Wheel deltas become portable scene scroll intent; the core owns overflow and bounds. */
export function bind_scroll(input:{surface:HTMLElement;frame:()=>RenderFrame|undefined;now_ms:()=>number;emit:(event:InputEvent,replace_key?:string)=>Result<void>}):()=>void{
 const wheel=(event:WheelEvent):void=>{
  if(event.ctrlKey||event.metaKey)return;
  const target=event.target instanceof Element?event.target.closest<HTMLElement>('[data-node-id]'):null;
  const frame=input.frame();const node=frame?.nodes.find(candidate=>candidate.id===target?.dataset.nodeId);
  if(!node||!target||!input.surface.contains(target))return;
  // A focused canvas or interactive svg takes the wheel as an encoder-like adjust (one detent per event); everything else scrolls.
  if(node.interaction.enabled&&(node.kind==='canvas'||node.kind==='svg')&&is_interactive(node)&&frame!.focus_id===node.id){
   const step=-Math.sign(event.deltaY||event.deltaX);if(step===0)return;
   const adjusted=input.emit({kind:'adjust',delta:step,source:'pointer',timestamp:input.now_ms(),repeat:false});
   if(adjusted.ok)event.preventDefault();return;
  }
  const bounds=input.surface.getBoundingClientRect();const unit=event.deltaMode===1?16:event.deltaMode===2?frame!.viewport.height:1;
  const dx=event.deltaX*unit*frame!.viewport.width/Math.max(1,bounds.width);const dy=event.deltaY*unit*frame!.viewport.height/Math.max(1,bounds.height);
  if(!Number.isFinite(dx)||!Number.isFinite(dy))return;
  // Deltas are additive, so they must not use the replaceable event queue.
  const accepted=input.emit({kind:'scroll',node_id:node.id,dx:Math.max(-4096,Math.min(4096,dx)),dy:Math.max(-4096,Math.min(4096,dy)),source:'pointer',timestamp:input.now_ms(),repeat:false});
  if(accepted.ok)event.preventDefault();
 };
 input.surface.addEventListener('wheel',wheel,{passive:false});return ()=>input.surface.removeEventListener('wheel',wheel);
}
