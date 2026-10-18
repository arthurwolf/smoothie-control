import type {NodeDefinition,RenderFrame,RenderNode} from "@smoothie-control/contracts";
import {is_interactive} from "../layout/hit_test.ts";
/** Enabled interactive source order, with stable explicit focus-order ties. */
export function focus_order(frame:Pick<RenderFrame,"nodes">,definitions:ReadonlyMap<string,NodeDefinition>):readonly string[]{return frame.nodes.map((n,index)=>({node:n,index})).filter(({node:n})=>n.interaction.enabled&&n.clip.width>0&&n.clip.height>0&&is_interactive(n)).map(({node:n,index})=>({id:n.id,order:definitions.get(n.id)?.layout?.focus_order??index,index})).sort((a,b)=>a.order-b.order||a.index-b.index).map(n=>n.id);}
/** Wrap focus traversal and never select an absent hidden/disabled node. */
export function move_focus(order:readonly string[],current:string|undefined,delta:number):string|undefined{if(!order.length)return undefined;const at=current?order.indexOf(current):-1;return order[((at<0?(delta>0?-1:0):at)+delta+order.length)%order.length];}

export type FocusDirection="up"|"down"|"left"|"right";
/** Closest focus-order node in `direction` (controls-and-indicators-v0.1 section 3): primary-axis delta must exceed 1/64, score = primary + 2 * |secondary| between node centers, lowest wins, ties keep the earlier focus-order index. No (known) focus: down/right take the first node, up/left the last. */
export function spatial_target(frame:Pick<RenderFrame,"nodes">,order:readonly string[],focus:string|undefined,direction:FocusDirection):string|undefined{
 const by_id=new Map<string,RenderNode>();for(const n of frame.nodes)by_id.set(n.id,n);const from=focus===undefined?undefined:by_id.get(focus);
 if(!from)return order.length?order[direction==="down"||direction==="right"?0:order.length-1]:undefined;
 const fx=from.bounds.x+from.bounds.width/2,fy=from.bounds.y+from.bounds.height/2;let best:string|undefined,best_score=0;
 for(const id of order){if(id===focus)continue;const n=by_id.get(id);if(!n||n.clip.width<=0||n.clip.height<=0)continue;const cx=n.bounds.x+n.bounds.width/2,cy=n.bounds.y+n.bounds.height/2;
  const primary=direction==="up"?fy-cy:direction==="down"?cy-fy:direction==="left"?fx-cx:cx-fx;if(!(primary>1/64))continue;
  const score=primary+2*Math.abs(direction==="up"||direction==="down"?cx-fx:cy-fy);if(best===undefined||score<best_score){best=id;best_score=score;}}
 return best;
}
