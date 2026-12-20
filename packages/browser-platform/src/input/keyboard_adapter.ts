import type { InputEvent, Result, RenderFrame } from '@smoothie-control/contracts';
import { ARROW_DIRECTION } from './control_scheme';
import { is_interactive } from '@smoothie-control/core';
/** Shell keys stay native. Runtime editing/IME owns text keys without machine activation. */
export function bind_keyboard(input:{surface:HTMLElement;frame:()=>RenderFrame|undefined;now_ms:()=>number;emit:(event:InputEvent)=>Result<void>}):()=>void{
 const pressed=new Set<string>();const {surface}=input;
 const handle=(event:KeyboardEvent):void=>{
  if(event.isComposing||event.key==='Process'||event.keyCode===229)return;
  const editing=event.target instanceof HTMLInputElement||event.target instanceof HTMLTextAreaElement||(event.target instanceof HTMLElement&&event.target.isContentEditable);
  const base={source:'keyboard' as const,timestamp:input.now_ms(),repeat:event.repeat};
  if(event.type==='keyup'){pressed.delete(event.key);input.emit({...base,kind:'key',key:event.key,pressed:false,modifiers:modifiers(event)});return;}
  pressed.add(event.key);
  if(event.key==='Tab'){const frame=input.frame();const nodes=frame?.nodes.filter(node=>node.interaction.enabled&&node.clip.width>0&&node.clip.height>0&&is_interactive(node))??[];const at=nodes.findIndex(node=>node.id===frame?.focus_id);if(!nodes.length||(event.shiftKey&&at===0)||(!event.shiftKey&&at===nodes.length-1&&at>=0))return;event.preventDefault();input.emit({...base,kind:event.shiftKey?'focus_previous':'focus_next'});return;}
  if(editing){if(event.key==='Enter'&&event.target instanceof HTMLInputElement){event.preventDefault();input.emit({...base,kind:'activate'});return;}if(event.key==='Escape'){event.preventDefault();input.emit({...base,kind:'back'});}return;}
  if(event.ctrlKey||event.metaKey||event.altKey)return;
  const direction=ARROW_DIRECTION[event.key];
  let normalized:InputEvent|undefined;
  if(event.key==='Enter'||event.key===' ')normalized={...base,kind:'activate'};
  else if(event.key==='Escape'||event.key==='Backspace')normalized={...base,kind:'back'};
  else if(direction){
   // The engine owns spatial navigation. Keep horizontal edits on adjustable controls.
   const frame=input.frame();
   const kind=frame?.nodes.find(node=>node.id===frame.focus_id)?.kind;
   const adjustable=kind==='number_input'||kind==='toggle'||kind==='list'||focused_surface(frame);
   normalized=adjustable&&(direction==='left'||direction==='right')
    ? {...base,kind:'adjust',delta:direction==='left'?-1:1}
    : {...base,kind:'focus_move',direction};
  }
  else if(surface_step(event.key)!==0&&focused_surface(input.frame()))normalized={...base,kind:'adjust',delta:surface_step(event.key)*(event.shiftKey?10:1)};
  if(normalized){event.preventDefault();input.emit(normalized);}else input.emit({...base,kind:'key',key:event.key,pressed:true,modifiers:modifiers(event)});
 };
 const down=(event:KeyboardEvent):void=>handle(event);const up=(event:KeyboardEvent):void=>handle(event);
 const clear=():void=>{for(const key of pressed)input.emit({kind:'key',key,pressed:false,modifiers:[],source:'keyboard',timestamp:input.now_ms(),repeat:false});pressed.clear();};
 surface.addEventListener('keydown',down);surface.addEventListener('keyup',up);surface.ownerDocument.defaultView?.addEventListener('blur',clear);const hidden=():void=>{if(surface.ownerDocument.hidden)clear();};surface.ownerDocument.addEventListener('visibilitychange',hidden);
 return ()=>{clear();surface.removeEventListener('keydown',down);surface.removeEventListener('keyup',up);surface.ownerDocument.defaultView?.removeEventListener('blur',clear);surface.ownerDocument.removeEventListener('visibilitychange',hidden);};
}
/** Keys that step a focused canvas or svg surface, like an encoder detent: plus/minus and page keys (shift multiplies by 10 at the call site). */
function surface_step(key:string):number{return key==='+'||key==='='||key==='PageUp'?1:key==='-'||key==='_'||key==='PageDown'?-1:0;}
function focused_surface(frame:RenderFrame|undefined):boolean{const node=frame?.nodes.find(candidate=>candidate.id===frame.focus_id);return node!==undefined&&(node.kind==='canvas'||node.kind==='svg')&&node.interaction.enabled&&is_interactive(node);}
function modifiers(event:KeyboardEvent):readonly string[]{return [event.ctrlKey?'control':'',event.altKey?'alt':'',event.shiftKey?'shift':'',event.metaKey?'meta':''].filter(Boolean);}
