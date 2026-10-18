import type {RenderFrame,RenderNode} from "@smoothie-control/contracts";
import {contains,safe_rect} from "./geometry.ts";
import {effective_round_layout,round_geometry} from "./round.ts";
/** Kinds that take pointer, focus and key input; svg only when it declares events (RenderNode.interactive). */
export const is_interactive=(n:RenderNode):boolean=>["button","toggle","number_input","text_input","list","canvas"].includes(n.kind)||n.kind==="svg"&&n.interactive===true;
/** Pointer region: the full chord circle on round viewports laid out as `chord` (controls-and-indicators-v0.1 section 6), the safe rectangle otherwise. */
function in_pointer_region(viewport:RenderFrame["viewport"],x:number,y:number):boolean{
 if(viewport.shape==="round"&&effective_round_layout(viewport).kind==="chord"){const g=round_geometry(viewport,{kind:"chord"}),dx=x-g.cx,dy=y-g.cy;return dx*dx+dy*dy<=g.radius*g.radius;}
 return contains(safe_rect(viewport),x,y);
}
/** Reverse source paint order; only live interactive targets inside the pointer region. */
export function hit_test(frame:RenderFrame,x:number,y:number):RenderNode|undefined{if(!in_pointer_region(frame.viewport,x,y))return undefined;return [...frame.nodes].reverse().find(n=>n.interaction.enabled&&is_interactive(n)&&contains(n.bounds,x,y)&&contains(n.clip,x,y));}
