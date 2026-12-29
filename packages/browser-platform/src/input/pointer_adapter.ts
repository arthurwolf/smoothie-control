import type { InputEvent, Result, RenderFrame } from '@smoothie-control/contracts';
import { is_interactive } from '@smoothie-control/core';
interface PointerState {readonly generation:string;readonly source:'pointer'|'touch';x:number;y:number;list_item?:{node_id:string;item_key:string};native_edit:boolean;down_x:number;down_y:number;node_id?:string;scrolling:boolean;button_bounds?:{x:number;y:number;width:number;height:number};}
/** Gesture ownership is tied to a screen identity, never frame repaint revisions. */
export function bind_pointer(input:{surface:HTMLElement;frame:()=>RenderFrame|undefined;now_ms:()=>number;emit:(event:InputEvent,replace_key?:string)=>Result<void>;open_context_menu?:()=>boolean}):()=>void{
 const active=new Map<number,PointerState>();const {surface}=input;const removers:(()=>void)[]=[];
 const identity=():string=>{const frame=input.frame();return `${frame?.screen_instance_id??0}:${frame?.plugin_session_id??0}`;};
 const coordinates=(event:PointerEvent):{x:number;y:number}=>{const bounds=surface.getBoundingClientRect();const frame=input.frame();return {x:(event.clientX-bounds.left)*(frame?.viewport.width??bounds.width)/Math.max(1,bounds.width),y:(event.clientY-bounds.top)*(frame?.viewport.height??bounds.height)/Math.max(1,bounds.height)};};
 const list_item=(target:Element|null):{node_id:string;item_key:string}|undefined=>{const option=target?.closest<HTMLElement>('[data-item-key]');const node=option?.closest<HTMLElement>('[data-node-id]');return option&&node&&surface.contains(node)&&option.dataset.itemKey!==undefined&&node.dataset.nodeId?{node_id:node.dataset.nodeId,item_key:option.dataset.itemKey}:undefined;};
 // File columns dispatch on stable-key selection. A subsequent Activate could
 // otherwise reach the newly revealed confirmation or a previous row.
 const file_column=(id:string):boolean=>id==='file_play'||id==='file_more'||id==='file_size'||id==='file_select'||id==='controller_files'||id==='local_programs_entries'||id==='mounted_programs_entries';
 // Canvas and interactive svg surfaces own touch drags (press/drag/release events), so those never become list scrolling.
 const owns_drag=(node_id:string):boolean=>{const node=input.frame()?.nodes.find(candidate=>candidate.id===node_id);return node!==undefined&&(node.kind==='canvas'||node.kind==='svg')&&is_interactive(node);};
 const cancel=(id:number,state:PointerState):void=>{input.emit({kind:'pointer_cancel',id,x:state.x,y:state.y,source:state.source,timestamp:input.now_ms(),repeat:false});active.delete(id);try{if(surface.hasPointerCapture(id))surface.releasePointerCapture(id);}catch{}};
 const native_editor=(target:EventTarget|null):boolean=>target instanceof Element&&target.closest('input,textarea,[contenteditable]:not([contenteditable="false"])')!==null;
 const context_menu=(event:MouseEvent):void=>{
  if(event.button!==2||!input.frame()||native_editor(event.target))return;
  if('pointerType' in event&&event.pointerType!=='mouse'&&event.pointerType!=='')return;
  if(input.open_context_menu?.())event.preventDefault();
 };
 surface.addEventListener('contextmenu',context_menu);
 removers.push(()=>surface.removeEventListener('contextmenu',context_menu));
 const handle=(event:PointerEvent):void=>{
  const point=coordinates(event);const state=active.get(event.pointerId);
  if(event.type==='pointerdown'){
   // Overlay buttons own their click. Capturing the pointer on the surface would retarget it.
   if(event.target instanceof Element && event.target.closest('.entry-screen'))return;
   const panel_field=event.target instanceof HTMLInputElement && event.target.dataset.nodeId!==undefined && event.target.type!=='number';
   if(!input.frame()||active.size>=16||event.pointerType==='mouse'&&event.button!==0||event.pointerType==='touch'&&!panel_field&&native_editor(event.target))return;surface.focus({preventScroll:true});const source=event.pointerType==='touch'?'touch':'pointer';
   const pressed_node=input.frame()?.nodes.find(node=>node.id===(event.target instanceof Element?event.target.closest<HTMLElement>('[data-node-id]')?.dataset.nodeId:undefined));const button_bounds=pressed_node?.kind==='button'?{...pressed_node.bounds}:undefined;
   const accepted=input.emit({kind:'pointer_down',id:event.pointerId,...point,source,timestamp:input.now_ms(),repeat:false});if(!accepted.ok)return;
   const node_id=event.target instanceof Element?event.target.closest<HTMLElement>('[data-node-id]')?.dataset.nodeId:undefined;
   const pointer_state:PointerState={generation:identity(),source,...point,native_edit:!panel_field && event.target instanceof HTMLInputElement,down_x:point.x,down_y:point.y,scrolling:false,...(button_bounds?{button_bounds}:{}),...(node_id?{node_id}:{}),...(list_item(event.target instanceof Element?event.target:null)?{list_item:list_item(event.target instanceof Element?event.target:null)}:{})};
   active.set(event.pointerId,pointer_state);
   try{surface.setPointerCapture(event.pointerId);}catch{}if(panel_field||!(event.target instanceof HTMLInputElement))event.preventDefault();return;
  }
  if(!state)return;const previous={x:state.x,y:state.y};state.x=point.x;state.y=point.y;
  if(state.generation!==identity()||event.type==='pointercancel'||event.type==='lostpointercapture'){cancel(event.pointerId,state);return;}
  if(event.type==='pointermove'&&state.source==='touch'&&!state.native_edit&&(!state.node_id||!owns_drag(state.node_id))){
   if(!state.scrolling&&Math.hypot(point.x-state.down_x,point.y-state.down_y)>8){state.scrolling=true;input.emit({kind:'pointer_cancel',id:event.pointerId,...point,source:'touch',timestamp:input.now_ms(),repeat:false});}
   if(state.scrolling){
    if(state.node_id){
     const accepted=input.emit({kind:'scroll',node_id:state.node_id,dx:previous.x-point.x,dy:previous.y-point.y,source:'touch',timestamp:input.now_ms(),repeat:false});
     if(!accepted.ok)cancel(event.pointerId,state);
    }
    event.preventDefault();return;
   }
  }
  if(state.scrolling&&event.type==='pointerup'){cancel(event.pointerId,state);event.preventDefault();return;}
  if(event.type==='pointerup'&&state.list_item){
   const item=list_item(surface.ownerDocument.elementFromPoint(event.clientX,event.clientY));
   const matches=item?.node_id===state.list_item.node_id&&item.item_key===state.list_item.item_key;
   if(file_column(state.list_item.node_id)){
    cancel(event.pointerId,state);
    if(matches)input.emit({kind:'select_item',...state.list_item,source:state.source,timestamp:input.now_ms(),repeat:false});
    return;
   }
   if(matches){
    const selected=input.emit({kind:'select_item',...state.list_item,source:state.source,timestamp:input.now_ms(),repeat:false});
    if(!selected.ok){cancel(event.pointerId,state);return;}
   }
  }
  // Focus may scroll a button between down and up. Preserve the press-relative point only for an unmoved tap; drags and releases outside the original button still cancel normally.
  const origin=state.button_bounds;const current=origin&&state.node_id?input.frame()?.nodes.find(node=>node.id===state.node_id):undefined;
  if(event.type==='pointerup'&&origin&&current&&Math.hypot(point.x-state.down_x,point.y-state.down_y)<=8&&point.x>=origin.x&&point.x<origin.x+origin.width&&point.y>=origin.y&&point.y<origin.y+origin.height){point.x+=current.bounds.x-origin.x;point.y+=current.bounds.y-origin.y;}
  const kind=event.type==='pointerup'?'pointer_up':'pointer_move';const result=input.emit({kind,id:event.pointerId,...point,source:state.source,timestamp:input.now_ms(),repeat:kind==='pointer_up'&&state.native_edit},kind==='pointer_move'?`pointer:${event.pointerId}`:undefined);
  if(!result.ok||kind==='pointer_up'){active.delete(event.pointerId);try{if(surface.hasPointerCapture(event.pointerId))surface.releasePointerCapture(event.pointerId);}catch{}}
 };
 for(const name of ['pointerdown','pointermove','pointerup','pointercancel','lostpointercapture']){const listener=(event:Event):void=>handle(event as PointerEvent);surface.addEventListener(name,listener);removers.push(()=>surface.removeEventListener(name,listener));}
 // Native clicks duplicate pointer-up activation. Keyboard is normalized separately.
 const click=(event:MouseEvent):void=>{if(event.detail===0){const target=event.target instanceof Element?event.target.closest<HTMLElement>('[data-node-id]'):null;if(target&&surface.contains(target)&&target.dataset.nodeId){const focused=input.emit({kind:'focus',node_id:target.dataset.nodeId,source:'platform',timestamp:input.now_ms(),repeat:false});if(!focused.ok)return;}const item=list_item(event.target instanceof Element?event.target:null);if(item)input.emit({kind:'select_item',...item,source:'keyboard',timestamp:input.now_ms(),repeat:false});if(!item||!file_column(item.node_id))input.emit({kind:'activate',source:'keyboard',timestamp:input.now_ms(),repeat:false});}event.preventDefault();event.stopPropagation();};surface.addEventListener('click',click);
 const blur=():void=>{for(const [id,state]of active)cancel(id,state);};surface.ownerDocument.defaultView?.addEventListener('blur',blur);const hidden=():void=>{if(surface.ownerDocument.hidden)blur();};surface.ownerDocument.addEventListener('visibilitychange',hidden);
 return ()=>{blur();for(const remove of removers)remove();surface.removeEventListener('click',click);surface.ownerDocument.defaultView?.removeEventListener('blur',blur);surface.ownerDocument.removeEventListener('visibilitychange',hidden);};
}
