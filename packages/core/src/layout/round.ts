import type {NodeDefinition,Rect,RoundLayout,Viewport} from "@smoothie-control/contracts";
import type {MeasuredNode,Size} from "./measure.ts";
import {bound_px,resolve_length} from "./measure.ts";
import {absolute_rect,layout_tree,type LayoutBox,type ScrollOffset} from "./flex.ts";
import {intersect,is_absolute,padding,snap} from "./geometry.ts";
/**
 * Round-display layout. The circle is inscribed in a square whose side is the diameter; squares
 * "float" into its four corners (and, recursively, into the corners those squares leave) so the
 * free space approximates the circle. Rows of content then flow around the floats exactly like
 * text around an image: each row may only use the horizontal span not covered by a float.
 * Pure arithmetic on 1/64 units; no platform behaviour.
 */
/** Round viewports without an explicit `round_layout` use exact chords; the native core implements the same default. */
export const DEFAULT_ROUND_LAYOUT:RoundLayout={kind:"chord"};
export const effective_round_layout=(viewport:Pick<Viewport,"round_layout">):RoundLayout=>viewport.round_layout??DEFAULT_ROUND_LAYOUT;
export interface RoundGeometry {readonly cx:number;readonly cy:number;readonly radius:number;readonly floats:readonly Rect[]}
const EDGE_MARGIN_RATIO=0.02;
const EPSILON=1/64;
/** Rows keep clear of the topmost and bottommost slivers of the circle, where chords are too short for any text. */
const VERTICAL_MARGIN_RATIO=0.1;
/** Largest square anchored at (u,v) from a quadrant corner whose far corner stays outside the circle of radius r centred at (r,r). */
function corner_square(r:number,u:number,v:number,limit_u:number,limit_v:number):number{
 const a=r-u,b=r-v;if(a<=0||b<=0||a*a+b*b<=r*r)return 0;
 const disc=2*r*r-(a-b)*(a-b);if(disc<0)return 0;
 return Math.max(0,Math.min((a+b-Math.sqrt(disc))/2,limit_u,limit_v));
}
/** Guillotine recursion: a square in the open corner, then recurse right of it and below it. */
function fill_quadrant(r:number,u:number,v:number,limit_u:number,limit_v:number,depth:number,out:Rect[]):void{
 if(depth<=0)return;const side=corner_square(r,u,v,limit_u-u,limit_v-v);if(side<1)return;
 out.push({x:u,y:v,width:side,height:side});
 fill_quadrant(r,u+side,v,limit_u,limit_v,depth-1,out);
 fill_quadrant(r,u,v+side,u+side,limit_v,depth-1,out);
}
export function round_geometry(viewport:Pick<Viewport,"width"|"height"|"safe_insets">,layout:RoundLayout):RoundGeometry{
 const i=viewport.safe_insets;const width=Math.max(0,viewport.width-i.left-i.right),height=Math.max(0,viewport.height-i.top-i.bottom);
 const radius=snap(Math.min(width,height)/2*(1-EDGE_MARGIN_RATIO));const cx=i.left+width/2,cy=i.top+height/2;const floats:Rect[]=[];
 if(layout.kind==="fractal"){
  const quadrant:Rect[]=[];fill_quadrant(radius,0,0,radius,radius,layout.depth,quadrant);
  for(const q of quadrant){const x0=snap(q.x),y0=snap(q.y),w=snap(q.width);
   for(const [sx,sy] of [[-1,-1],[1,-1],[-1,1],[1,1]] as const)floats.push({x:snap(sx<0?cx-radius+x0:cx+radius-x0-w),y:snap(sy<0?cy-radius+y0:cy+radius-y0-w),width:w,height:w});}
 }
 return {cx,cy,radius,floats};
}
/** Horizontal span usable by a row covering [top,bottom): the narrowest span any float or the circle leaves. */
export function row_span(g:RoundGeometry,layout:RoundLayout,top:number,bottom:number):{left:number;right:number}{
 if(top<g.cy-g.radius-EPSILON||bottom>g.cy+g.radius+EPSILON)return {left:g.cx,right:g.cx};
 if(layout.kind==="chord"){const far=Math.max(Math.abs(top-g.cy),Math.abs(bottom-g.cy));const half=far>=g.radius?0:Math.sqrt(g.radius*g.radius-far*far);return {left:g.cx-half,right:g.cx+half};}
 let left=g.cx-g.radius,right=g.cx+g.radius;
 for(const f of g.floats){if(f.y>=bottom||f.y+f.height<=top)continue;if(f.x+f.width/2<g.cx)left=Math.max(left,f.x+f.width);else right=Math.min(right,f.x);}
 return {left,right};
}
export interface RoundFlowArguments {
 readonly root:MeasuredNode;readonly viewport:Viewport;readonly layout:RoundLayout;readonly scroll:Map<string,ScrollOffset>;
 readonly measure:(node:NodeDefinition,available:Size,allocated?:Partial<Size>)=>MeasuredNode;
}
/** Flow the root's children top to bottom around the floats. Returns every layout box, root included. */
export function layout_round(args:RoundFlowArguments):readonly LayoutBox[]{
 const {root,viewport,layout,scroll}=args;const g=round_geometry(viewport,layout);const full:Rect={x:0,y:0,width:viewport.width,height:viewport.height};
 const l=root.node.layout,pad=padding(l?.padding),gap=l?.gap??0,align=l?.align??"stretch";const kids=(root.node.children??[]).filter(c=>!is_absolute(c));
 const out:LayoutBox[]=[{measured:root,bounds:full,clip:full}];
 // Absolute children of the root sit on the full viewport after the flowed rows; z orders them among themselves.
 const floating=():readonly LayoutBox[]=>{const rest:LayoutBox[]=[];const items=root.children.filter(c=>is_absolute(c.node)).map((m,index)=>({m,index})).sort((a,b)=>(a.m.node.layout?.z??0)-(b.m.node.layout?.z??0)||a.index-b.index);for(const item of items){const settled=args.measure(item.m.node,{width:full.width,height:full.height});const rect=absolute_rect(settled,full);const placed=item.m.node.layout?.wrap?args.measure(item.m.node,{width:full.width,height:full.height},{width:rect.width,height:rect.height}):settled;for(const box of layout_tree(placed,rect,scroll,full,args.measure))rest.push(box);}return rest;};
 if(!kids.length)return [...out,...floating()];
 const margin=g.radius*VERTICAL_MARGIN_RATIO;const top=g.cy-g.radius+margin+pad.top,bottom=g.cy+g.radius-margin-pad.bottom,span=Math.max(0,bottom-top);
 let widths=kids.map(()=>2*g.radius*0.7);let placed:{m:MeasuredNode;b:Rect}[]=[];
 for(let pass=0;pass<3;pass++){
  const measured=kids.map((child,index)=>{const width=Math.max(1,widths[index]??1);return args.measure(child,{width,height:span},child.layout?.wrap?{width}:undefined);});
  const natural=measured.map(m=>m.size.height);const total=natural.reduce((a,b)=>a+b,0)+gap*(kids.length-1);let free=span-total;
  const heights=[...natural];
  if(free>0){const weights=kids.map(c=>c.layout?.grow??0),sum=weights.reduce((a,b)=>a+b,0);if(sum>0){for(let i=0;i<heights.length;i++)heights[i]=(heights[i]??0)+free*(weights[i]??0)/sum;free=0;}}
  else if(free<0){const weights=kids.map((c,i)=>(c.layout?.shrink??1)*(natural[i]??0)),sum=weights.reduce((a,b)=>a+b,0);if(sum>0){for(let i=0;i<heights.length;i++)heights[i]=Math.max(0,(heights[i]??0)+free*(weights[i]??0)/sum);free=0;}}
  const cursor_start=top+(l?.justify==="end"?Math.max(0,free):l?.justify==="center"?Math.max(0,free)/2:0);let cursor=cursor_start;
  const spacing=gap+(l?.justify==="space_between"&&kids.length>1?Math.max(0,free)/(kids.length-1):0);
  placed=[];widths=[];
  for(let i=0;i<kids.length;i++){
   const child=measured[i] as MeasuredNode;const h=heights[i]??0;const free_span=row_span(g,layout,cursor,cursor+h);
   const avail=Math.max(0,free_span.right-free_span.left-pad.left-pad.right);const left=free_span.left+pad.left;
   const wanted=resolve_length(child.node.layout?.width,avail,child.size.width);const stretch=align==="stretch"&&(child.node.layout?.width===undefined||child.node.layout.width==="auto");
   const w=Math.max(bound_px(child.node.layout?.min_width,avail,0),Math.min(avail,bound_px(child.node.layout?.max_width,avail,16777216),stretch?avail:wanted));
   const x=align==="end"?left+avail-w:align==="start"||align==="stretch"?left:left+(avail-w)/2;
   placed.push({m:child,b:{x:snap(x),y:snap(cursor),width:snap(w),height:snap(h)}});widths.push(avail);cursor+=h+spacing;
  }
 }
 for(const item of placed){
  // Remeasure at the final width so text wraps for the band it sits in.
  const settled=args.measure(item.m.node,{width:item.b.width,height:item.b.height},item.m.node.layout?.wrap?{width:item.b.width,height:item.b.height}:undefined);
  for(const box of layout_tree(settled,item.b,scroll,intersect(full,item.b),args.measure))out.push(box);
 }
 return [...out,...floating()];
}
