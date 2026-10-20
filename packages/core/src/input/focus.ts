import type {NodeDefinition,RenderFrame,RenderNode} from "@smoothie-control/contracts";
import {is_interactive} from "../layout/hit_test.ts";
import {parent_map} from "../layout/reveal.ts";
/** A node a scroll container window hides entirely is still reachable: scrolling brings it in (controls-and-indicators-v0.1 section 7). */
export function focusable_clip(node:RenderNode,by_id:ReadonlyMap<string,RenderNode>,definitions:ReadonlyMap<string,NodeDefinition>,parents:ReadonlyMap<string,string>):boolean{
 if(node.clip.width>0&&node.clip.height>0)return true;if(node.bounds.width<=0||node.bounds.height<=0)return false;
 for(let id=parents.get(node.id),depth=0;id!==undefined&&depth<=definitions.size;id=parents.get(id),depth++){const holder=by_id.get(id);if(definitions.get(id)?.layout?.overflow==="scroll"&&holder!==undefined&&holder.clip.width>0&&holder.clip.height>0)return true;}
 return false;}
/** Enabled interactive source order, with stable explicit focus-order ties; nodes scrolled out of a scroll window stay in. */
export function focus_order(frame:Pick<RenderFrame,"nodes">,definitions:ReadonlyMap<string,NodeDefinition>):readonly string[]{const by_id=new Map<string,RenderNode>(frame.nodes.map(n=>[n.id,n])),parents=parent_map(definitions);return frame.nodes.map((n,index)=>({node:n,index})).filter(({node:n})=>n.interaction.enabled&&is_interactive(n)&&focusable_clip(n,by_id,definitions,parents)).map(({node:n,index})=>({id:n.id,order:definitions.get(n.id)?.layout?.focus_order??index,index})).sort((a,b)=>a.order-b.order||a.index-b.index).map(n=>n.id);}
/** Wrap focus traversal and never select an absent hidden/disabled node. */
export function move_focus(order:readonly string[],current:string|undefined,delta:number):string|undefined{if(!order.length)return undefined;const at=current?order.indexOf(current):-1;return order[((at<0?(delta>0?-1:0):at)+delta+order.length)%order.length];}

export type FocusDirection="up"|"down"|"left"|"right";
/** Closest focus-order node in `direction` (controls-and-indicators-v0.1 section 3): primary-axis delta must exceed 1/64, score = primary + 2 * |secondary| between node centers, lowest wins, ties keep the earlier focus-order index. No (known) focus: down/right take the first node, up/left the last. */
export function spatial_target(frame:Pick<RenderFrame,"nodes">,order:readonly string[],focus:string|undefined,direction:FocusDirection):string|undefined{
 const by_id=new Map<string,RenderNode>();for(const n of frame.nodes)by_id.set(n.id,n);const from=focus===undefined?undefined:by_id.get(focus);
 if(!from)return order.length?order[direction==="down"||direction==="right"?0:order.length-1]:undefined;
 const fx=from.bounds.x+from.bounds.width/2,fy=from.bounds.y+from.bounds.height/2;let best:string|undefined,best_score=0;
 for(const id of order){if(id===focus)continue;const n=by_id.get(id);if(!n)continue;const cx=n.bounds.x+n.bounds.width/2,cy=n.bounds.y+n.bounds.height/2;
  const primary=direction==="up"?fy-cy:direction==="down"?cy-fy:direction==="left"?fx-cx:cx-fx;if(!(primary>1/64))continue;
  const score=primary+2*Math.abs(direction==="up"||direction==="down"?cx-fx:cy-fy);if(best===undefined||score<best_score){best=id;best_score=score;}}
 return best;
}

/** After a scroll: the node that takes focus when the focused one scrolled out of its window (controls-and-indicators-v0.1 section 7). Fully visible beats partly visible; the nearest center wins, ties keep the earlier focus-order index; only nodes under the same scroll container qualify. */
export function follow_scroll_target(frame:Pick<RenderFrame,"nodes">,definitions:ReadonlyMap<string,NodeDefinition>,focus:string):string|undefined{
 const by_id=new Map<string,RenderNode>(frame.nodes.map(n=>[n.id,n])),from=by_id.get(focus);if(!from||from.clip.width>0&&from.clip.height>0)return undefined;
 const parents=parent_map(definitions),scroller_of=(id:string):string|undefined=>{for(let at=parents.get(id),depth=0;at!==undefined&&depth<=definitions.size;at=parents.get(at),depth++)if(definitions.get(at)?.layout?.overflow==="scroll")return at;return undefined;};
 const holder=scroller_of(focus);if(holder===undefined)return undefined;
 const fx=from.bounds.x+from.bounds.width/2,fy=from.bounds.y+from.bounds.height/2;let best:string|undefined,best_whole=false,best_distance=0;
 for(const id of focus_order(frame,definitions)){const n=by_id.get(id);if(!n||id===focus||n.clip.width<=0||n.clip.height<=0||scroller_of(id)!==holder)continue;
  const whole=n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height,dx=n.bounds.x+n.bounds.width/2-fx,dy=n.bounds.y+n.bounds.height/2-fy,distance=dx*dx+dy*dy;
  if(best===undefined||(whole&&!best_whole)||(whole===best_whole&&distance<best_distance)){best=id;best_whole=whole;best_distance=distance;}}
 return best;}
