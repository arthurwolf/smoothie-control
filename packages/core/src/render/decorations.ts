import type {ControlScheme,DrawPrimitive,NodeDefinition,Rect,RenderNode} from "@smoothie-control/contracts";
import {focus_order,move_focus,spatial_target,type FocusDirection} from "../input/focus.ts";
import {intersect,snap} from "../layout/geometry.ts";
import type {LayoutBox} from "../layout/flex.ts";
import {format_hex,parse_hex} from "../state/binding_functions.ts";
/**
 * Decoration layer (controls-and-indicators-v0.1): engine-generated canvas nodes appended after all content nodes. Key hints show
 * how the active control scheme reaches each focusable node; scroll-more indicators mark hidden content. Arithmetic is `+ - * /`,
 * comparisons and `snap` only, so the native core reproduces every `draw` array literally.
 */
export type HintGlyph=FocusDirection|"cw"|"ccw"|"next";
export type MoreSide="top"|"bottom"|"left"|"right";
/** Alpha bytes: key cap fill, key glyph, indicator pill, indicator chevron. */
export const HINT_CAP_ALPHA=0x38,HINT_GLYPH_ALPHA=0xb3,MORE_PILL_ALPHA=0x59,MORE_CHEVRON_ALPHA=0xb3;
/** Key cap size bounds, right inset from the owner's clipped right edge. */
export const HINT_MIN_SIZE=8,HINT_MAX_SIZE=16,HINT_RIGHT_INSET=6;
/** Extra clear pixels between the label area and the key cap inside the reserved gutter. */
export const HINT_GUTTER_PAD=2;
/** Pill length, thickness, inset from the owner's clipped edge, blip travel, chevron half width and half height, pill radius, chevron width. */
export const MORE_LENGTH=28,MORE_THICKNESS=10,MORE_INSET=4,MORE_TRAVEL=4,MORE_CHEVRON_HALF_WIDTH=4,MORE_CHEVRON_HALF_HEIGHT=2,MORE_RADIUS=5,MORE_CHEVRON_WIDTH=2;
/** Blip period in milliseconds (2 Hz) and the animation rate a frame with indicators requests. */
export const MORE_PERIOD_MS=500,MORE_FPS=20;
const SCROLL_EPSILON=1/64;
const FALLBACK_FOREGROUND="#ffffff";
/** Owner foreground with its alpha channel replaced by `alpha` (0..255); unparsable colors fall back to white. */
export const tint=(color:string|undefined,alpha:number):string=>format_hex({...(parse_hex(color??"")??{r:255,g:255,b:255,a:255}),a:alpha});
/**
 * Ease-in-out quadratic blip, 0..1..0 over one period: triangle wave `w` of the integer phase, then `e = 2 w^2` below one half
 * and `1 - 2 (1 - w)^2` above. Returns the eased value for an event time.
 */
export function blip_ease(now_ms:number):number{
 const phase=(now_ms%MORE_PERIOD_MS)/MORE_PERIOD_MS,w=1-Math.abs(2*phase-1);
 return w<0.5?2*w*w:1-2*(1-w)*(1-w);
}
/** Hint glyph for each reachable target; the first direction in scheme order claims a target, the focused node is never hinted. */
export function hint_targets(frame:{readonly nodes:readonly RenderNode[]},order:readonly string[],focus:string|undefined,scheme:ControlScheme):ReadonlyMap<string,HintGlyph>{
 const out=new Map<string,HintGlyph>();const claim=(target:string|undefined,glyph:HintGlyph):void=>{if(target!==undefined&&target!==focus&&!out.has(target))out.set(target,glyph);};
 if(scheme==="cross")for(const direction of ["up","down","left","right"] as const)claim(spatial_target(frame,order,focus,direction),direction);
 else if(scheme==="encoder"&&order.length>1){claim(move_focus(order,focus,1),"cw");claim(move_focus(order,focus,-1),"ccw");}
 else if(scheme==="two_button")claim(move_focus(order,focus,1),"next");
 return out;
}
const point=(x:number,y:number):{x:number;y:number}=>({x:snap(x),y:snap(y)});
const triangle=(apex:{x:number;y:number},b0:{x:number;y:number},b1:{x:number;y:number},color:string):DrawPrimitive=>({kind:"triangle",points:[apex,b0,b1],color});
/** Glyph primitives in key-cap local coordinates. m = s/2, a = s*0.22, r = s*0.28, t = s*0.12 (ring and bar thickness), d = s*0.16 (cw/ccw triangle shift), h = s*0.1 (next triangle shift), g = s*0.08 (gap before the bar). */
export function glyph_primitives(glyph:HintGlyph,s:number,color:string):DrawPrimitive[]{
 const m=s/2,a=s*0.22,r=s*0.28,t=s*0.12,d=s*0.16,h=s*0.1,g=s*0.08;
 switch(glyph){
  case "up":return [triangle(point(m,m-r),point(m-r,m+a),point(m+r,m+a),color)];
  case "down":return [triangle(point(m,m+r),point(m-r,m-a),point(m+r,m-a),color)];
  case "left":return [triangle(point(m-r,m),point(m+a,m-r),point(m+a,m+r),color)];
  case "right":return [triangle(point(m+r,m),point(m-a,m-r),point(m-a,m+r),color)];
  case "cw":return [triangle(point(m,m+r+d),point(m-r,m-a+d),point(m+r,m-a+d),color),{kind:"ring",x:snap(m),y:snap(m),radius:snap(r),thickness:snap(t),color,start_angle:180,end_angle:360}];
  case "ccw":return [triangle(point(m,m-r-d),point(m-r,m+a-d),point(m+r,m+a-d),color),{kind:"ring",x:snap(m),y:snap(m),radius:snap(r),thickness:snap(t),color,start_angle:0,end_angle:180}];
  case "next":return [triangle(point(m+r-h,m),point(m-a-h,m-r),point(m-a-h,m+r),color),{kind:"rect",x:snap(m+r-h+g),y:snap(m-r),width:snap(t),height:snap(r*2),color}];
 }
}
const decoration=(id:string,owner:RenderNode,bounds:Rect,draw:DrawPrimitive[]):RenderNode|undefined=>{
 const clip=intersect(bounds,owner.clip);if(clip.width<=0||clip.height<=0)return undefined;
 return {id,kind:"canvas",bounds,clip,style:{foreground:owner.style.foreground??FALLBACK_FOREGROUND,background:"#00000000"},draw,decoration:true,interaction:{enabled:false,focused:false,pressed:false,busy:false,unknown:false},a11y:{label:"",role:"presentation"}};
};
/** Key cap `~hint.<id>`: a square at the right end of the owner's clipped bounds, vertically centered. */
const hint_size=(height:number):number=>snap(Math.min(HINT_MAX_SIZE,Math.max(HINT_MIN_SIZE,Math.floor(height-8))));
/**
 * Right gutter a focusable button/toggle reserves while a control scheme is active (`content_inset_right`): key cap size + right inset
 * + pad, snapped. Constant whether or not a hint is currently shown, so labels do not jitter as focus moves; 0 when the node is
 * narrower than three gutters.
 */
export function hint_gutter(owner:RenderNode):number{
 const c=intersect(owner.bounds,owner.clip);if(c.width<=0||c.height<=0)return 0;
 const gutter=snap(hint_size(c.height)+HINT_RIGHT_INSET+HINT_GUTTER_PAD);
 return c.width<3*gutter?0:gutter;
}
/** Adds `content_inset_right` to every enabled focusable button/toggle; the other nodes pass through unchanged. */
export function apply_hint_gutter(nodes:readonly RenderNode[],controls:ControlScheme):RenderNode[]{
 if(controls==="none")return [...nodes];
 return nodes.map(n=>{
  if(n.decoration||(n.kind!=="button"&&n.kind!=="toggle")||!n.interaction.enabled)return n;
  const gutter=hint_gutter(n);return gutter>0?{...n,content_inset_right:gutter}:n;
 });
}
function hint_node(owner:RenderNode,glyph:HintGlyph):RenderNode|undefined{
 const c=intersect(owner.bounds,owner.clip);if(c.width<=0||c.height<=0)return undefined;
 const s=hint_size(c.height);
 const bounds:Rect={x:snap(c.x+c.width-HINT_RIGHT_INSET-s),y:snap(c.y+c.height/2-s/2),width:s,height:s};
 return decoration(`~hint.${owner.id}`,owner,bounds,[{kind:"rounded_rect",x:0,y:0,width:s,height:s,radius:snap(s/4),color:tint(owner.style.foreground,HINT_CAP_ALPHA)},...glyph_primitives(glyph,s,tint(owner.style.foreground,HINT_GLYPH_ALPHA))]);
}
/** Chevron vertices relative to the pill center, pointing toward the hidden content. */
const CHEVRON:Readonly<Record<MoreSide,readonly [number,number][]>>={
 top:[[-MORE_CHEVRON_HALF_WIDTH,MORE_CHEVRON_HALF_HEIGHT],[0,-MORE_CHEVRON_HALF_HEIGHT],[MORE_CHEVRON_HALF_WIDTH,MORE_CHEVRON_HALF_HEIGHT]],
 bottom:[[-MORE_CHEVRON_HALF_WIDTH,-MORE_CHEVRON_HALF_HEIGHT],[0,MORE_CHEVRON_HALF_HEIGHT],[MORE_CHEVRON_HALF_WIDTH,-MORE_CHEVRON_HALF_HEIGHT]],
 left:[[MORE_CHEVRON_HALF_HEIGHT,-MORE_CHEVRON_HALF_WIDTH],[-MORE_CHEVRON_HALF_HEIGHT,0],[MORE_CHEVRON_HALF_HEIGHT,MORE_CHEVRON_HALF_WIDTH]],
 right:[[-MORE_CHEVRON_HALF_HEIGHT,-MORE_CHEVRON_HALF_WIDTH],[MORE_CHEVRON_HALF_HEIGHT,0],[-MORE_CHEVRON_HALF_HEIGHT,MORE_CHEVRON_HALF_WIDTH]],
};
/** Indicator `~more.<id>.<side>`: the pill's travel region sits flush on the owner's clipped edge; the pill rests MORE_INSET inside it and blips toward the edge by `offset`. */
function more_node(owner:RenderNode,side:MoreSide,offset:number):RenderNode|undefined{
 const c=owner.clip,vertical=side==="left"||side==="right",depth=MORE_INSET+MORE_THICKNESS;
 const bounds:Rect=vertical?{x:snap(side==="left"?c.x:c.x+c.width-depth),y:snap(c.y+c.height/2-MORE_LENGTH/2),width:depth,height:MORE_LENGTH}:{x:snap(c.x+c.width/2-MORE_LENGTH/2),y:snap(side==="top"?c.y:c.y+c.height-depth),width:MORE_LENGTH,height:depth};
 const along=side==="top"||side==="left"?snap(MORE_INSET-offset):snap(offset);
 const px=vertical?along:0,py=vertical?0:along,pw=vertical?MORE_THICKNESS:MORE_LENGTH,ph=vertical?MORE_LENGTH:MORE_THICKNESS;
 const cx=px+pw/2,cy=py+ph/2;
 return decoration(`~more.${owner.id}.${side}`,owner,bounds,[{kind:"rounded_rect",x:px,y:py,width:pw,height:ph,radius:MORE_RADIUS,color:tint(owner.style.foreground,MORE_PILL_ALPHA)},{kind:"polyline",points:CHEVRON[side].map(([dx,dy])=>point(cx+dx,cy+dy)),color:tint(owner.style.foreground,MORE_CHEVRON_ALPHA),width:MORE_CHEVRON_WIDTH}]);
}
/** Hidden sides of one box, in the fixed order top, bottom, left, right: scroll container offsets and extents, or the window of a windowed list. */
function hidden_sides(box:LayoutBox):MoreSide[]{
 const sides:Record<MoreSide,boolean>={top:false,bottom:false,left:false,right:false},node=box.measured.node,sc=box.scroll;
 if(sc){sides.top=sc.offset_y>SCROLL_EPSILON;sides.bottom=sc.extent_y-sc.inner_height-sc.offset_y>SCROLL_EPSILON;sides.left=sc.offset_x>SCROLL_EPSILON;sides.right=sc.extent_x-sc.inner_width-sc.offset_x>SCROLL_EPSILON;}
 if(node.kind==="list"){const start=node.window_start??0;if(start>0)sides.top=true;if(start+(node.window_size??32)<(node.items?.length??0))sides.bottom=true;}
 return (["top","bottom","left","right"] as const).filter(side=>sides[side]);
}
export interface DecorationArguments {readonly nodes:readonly RenderNode[];readonly boxes:readonly LayoutBox[];readonly definitions:ReadonlyMap<string,NodeDefinition>;readonly focus_id?:string;readonly controls:ControlScheme;readonly now_ms:number}
/** All hint nodes by owner paint order, then all indicator nodes by owner paint order; `nodes[i]` is the rendering of `boxes[i]`. */
export function build_decorations(args:DecorationArguments):RenderNode[]{
 const out:RenderNode[]=[];const frame={nodes:args.nodes};
 if(args.controls!=="none"){
  const order=focus_order(frame,args.definitions),focus=args.focus_id!==undefined&&order.includes(args.focus_id)?args.focus_id:undefined,targets=hint_targets(frame,order,focus,args.controls);
  if(targets.size)for(const owner of args.nodes){const glyph=targets.get(owner.id);const node=glyph===undefined?undefined:hint_node(owner,glyph);if(node)out.push(node);}
 }
 const offset=snap(MORE_TRAVEL*blip_ease(args.now_ms));
 for(let i=0;i<args.boxes.length;i++){const owner=args.nodes[i],box=args.boxes[i];if(!owner||!box||owner.clip.width<=0||owner.clip.height<=0)continue;for(const side of hidden_sides(box)){const node=more_node(owner,side,offset);if(node)out.push(node);}}
 return out;
}
