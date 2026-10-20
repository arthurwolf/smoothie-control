import type {NodeDefinition,Rect} from "@smoothie-control/contracts";
import type {LayoutBox,ScrollOffset} from "./flex.ts";
import {padding,snap} from "./geometry.ts";
/** Context kept between a revealed node and the window edge, so the next entry peeks in (controls-and-indicators-v0.1 section 7). */
export const REVEAL_MARGIN=8;
/** Parent id of every node in a definition map. */
export function parent_map(definitions:ReadonlyMap<string,NodeDefinition>):Map<string,string>{const parents=new Map<string,string>();for(const node of definitions.values())for(const child of node.children??[])if(definitions.has(child.id))parents.set(child.id,node.id);return parents;}
/** New offset on one axis that brings [start, start+size) into the window [window_start, window_start+window_size) with the margin; unchanged when it already fits. */
function revealed_offset(start:number,size:number,window_start:number,window_size:number,offset:number):number{
 const free=window_size-size;if(free<=0)return offset+(start-window_start);
 const margin=Math.min(REVEAL_MARGIN,free/2),low=window_start+margin,high=window_start+window_size-margin;
 if(start<low)return offset+(start-low);if(start+size>high)return offset+(start+size-high);return offset;}
/**
 * Scroll every scroll-container ancestor of `target_id`, innermost first, just enough to show it (controls-and-indicators-v0.1 section 7).
 * Offsets are written to `scroll` already clamped to the content extent; returns true when any offset changed.
 */
export function reveal_node(boxes:readonly LayoutBox[],definitions:ReadonlyMap<string,NodeDefinition>,scroll:Map<string,ScrollOffset>,target_id:string):boolean{
 const by_id=new Map<string,LayoutBox>();for(const box of boxes)by_id.set(box.measured.node.id,box);const target=by_id.get(target_id);if(!target||target.bounds.width<=0||target.bounds.height<=0)return false;
 const parents=parent_map(definitions);let rect:Rect={...target.bounds};let changed=false;
 for(let id=parents.get(target_id),depth=0;id!==undefined&&depth<=definitions.size;id=parents.get(id),depth++){
  const box=by_id.get(id),extent=box?.scroll;if(!box||!extent)continue;
  const pad=padding(box.measured.node.layout?.padding),window:Rect={x:box.bounds.x+pad.left,y:box.bounds.y+pad.top,width:extent.inner_width,height:extent.inner_height};
  const old=scroll.get(id)??{x:0,y:0};
  const next_x=snap(Math.max(0,Math.min(revealed_offset(rect.x,rect.width,window.x,window.width,old.x),extent.extent_x-extent.inner_width)));
  const next_y=snap(Math.max(0,Math.min(revealed_offset(rect.y,rect.height,window.y,window.height,old.y),extent.extent_y-extent.inner_height)));
  if(next_x===old.x&&next_y===old.y)continue;
  rect={...rect,x:rect.x-(next_x-old.x),y:rect.y-(next_y-old.y)};scroll.set(id,{x:next_x,y:next_y});changed=true;}
 return changed;}
