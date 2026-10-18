import type {Limits,NodeDefinition,RenderFrame,ScreenDefinition} from "@smoothie-control/contracts";
import {MORE_FPS} from "../render/decorations.ts";
/**
 * Animation clock (components-v0.1 section 10.1). A screen or a visible node asks for `animate: {fps}`; the runtime caps the
 * request with `limits.max_animation_fps` and rebuilds the frame on `tick` events at most once per frame interval.
 * A frame holding a scroll-more indicator (`~more.*` decoration, controls-and-indicators-v0.1 section 5) also requests
 * `min(20, limits.max_animation_fps)`; the two requests combine by `max`.
 */
export function animation_fps(s:{readonly definition:ScreenDefinition;readonly definitions:ReadonlyMap<string,NodeDefinition>;readonly frame?:RenderFrame},limits:Limits):number{
 let fps=s.definition.animate?.fps??0;for(const node of s.definitions.values())if(node.animate!==undefined&&node.animate.fps>fps)fps=node.animate.fps;
 const content=Math.max(0,Math.min(fps,limits.max_animation_fps));
 return s.frame?.nodes.some(n=>n.decoration===true&&n.id.startsWith("~more."))?Math.max(content,Math.min(MORE_FPS,limits.max_animation_fps)):content;
}
/** Whole-millisecond frame interval; the same integer rule on every platform. */
export const frame_interval=(fps:number):number=>Math.floor(1000/fps);
