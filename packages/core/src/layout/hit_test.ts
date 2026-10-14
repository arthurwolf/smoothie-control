import type {RenderFrame,RenderNode} from "@smoothie-control/contracts";
import {contains,safe_rect} from "./geometry.ts";
/** Reverse source paint order; only live interactive targets inside safe region. */
export function hit_test(frame:RenderFrame,x:number,y:number):RenderNode|undefined{if(!contains(safe_rect(frame.viewport),x,y))return undefined;return [...frame.nodes].reverse().find(n=>n.interaction.enabled&&["button","toggle","number_input","text_input","list","canvas"].includes(n.kind)&&contains(n.bounds,x,y)&&contains(n.clip,x,y));}
