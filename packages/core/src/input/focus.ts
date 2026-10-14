import type {NodeDefinition,RenderFrame} from "@smoothie-control/contracts";
/** Enabled interactive source order, with stable explicit focus-order ties. */
export function focus_order(frame:RenderFrame,definitions:ReadonlyMap<string,NodeDefinition>):readonly string[]{return frame.nodes.map((n,index)=>({node:n,index})).filter(({node:n})=>n.interaction.enabled&&n.clip.width>0&&n.clip.height>0&&["button","toggle","number_input","text_input","list","canvas"].includes(n.kind)).map(({node:n,index})=>({id:n.id,order:definitions.get(n.id)?.layout?.focus_order??index,index})).sort((a,b)=>a.order-b.order||a.index-b.index).map(n=>n.id);}
/** Wrap focus traversal and never select an absent hidden/disabled node. */
export function move_focus(order:readonly string[],current:string|undefined,delta:number):string|undefined{if(!order.length)return undefined;const at=current?order.indexOf(current):-1;return order[((at<0?(delta>0?-1:0):at)+delta+order.length)%order.length];}
