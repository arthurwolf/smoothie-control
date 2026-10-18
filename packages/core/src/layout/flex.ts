import type {Inset,Rect,NodeDefinition} from "@smoothie-control/contracts";
import type {MeasuredNode} from "./measure.ts";
import {bound_px,resolve_length,text_wrap_mode} from "./measure.ts";
import {intersect,is_absolute,padding,snap} from "./geometry.ts";
/** Scroll geometry of an `overflow: scroll` box in the box's own coordinates: content extent and inner (padding-excluded) size per axis, plus the clamped offset. */
export interface ScrollExtent {readonly extent_x:number;readonly extent_y:number;readonly inner_width:number;readonly inner_height:number;readonly offset_x:number;readonly offset_y:number}
export interface LayoutBox {readonly measured:MeasuredNode;readonly bounds:Rect;readonly clip:Rect;/** Present only for scroll containers; consumed by the scroll-more indicators. */readonly scroll?:ScrollExtent}
export interface ScrollOffset {x:number;y:number}
const inset_px=(value:Inset|undefined,total:number):number|undefined=>value===undefined?undefined:typeof value==="number"?value:total*value.percent/100;
/**
 * Rectangle of an absolutely positioned node inside `container` (1/64 snapped). An unset inset pair uses the measured size;
 * opposite insets with an auto size stretch the node; no inset on an axis means 0 from the container start.
 */
export function absolute_rect(m:MeasuredNode,container:Rect):Rect{
 const l=m.node.layout;const left=inset_px(l?.left,container.width),right=inset_px(l?.right,container.width),top=inset_px(l?.top,container.height),bottom=inset_px(l?.bottom,container.height);
 const auto=(v:unknown):boolean=>v===undefined||v==="auto";
 const clamp=(v:number,min:number|undefined,max:number|undefined):number=>Math.max(min??0,Math.min(max??16777216,v));
 const width=left!==undefined&&right!==undefined&&auto(l?.width)?clamp(Math.max(0,container.width-left-right),bound_px(l?.min_width,container.width,0),bound_px(l?.max_width,container.width,16777216)):m.size.width;
 const height=top!==undefined&&bottom!==undefined&&auto(l?.height)?clamp(Math.max(0,container.height-top-bottom),bound_px(l?.min_height,container.height,0),bound_px(l?.max_height,container.height,16777216)):m.size.height;
 const x=left!==undefined?container.x+left:right!==undefined?container.x+container.width-right-width:container.x;
 const y=top!==undefined?container.y+top:bottom!==undefined?container.y+container.height-bottom-height:container.y;
 return {x:snap(x),y:snap(y),width:snap(width),height:snap(height)};
}
/** Deterministic clamped flex allocation with bounded freeze/redistribution; `total` is the definite inner main extent used for percent bounds. */
function allocate(children:readonly MeasuredNode[],bases:readonly number[],space:number,row:boolean,total:number,default_shrink:number):number[]{
 const sizes=[...bases],frozen=new Set<number>();const minimum=children.map(c=>bound_px(row?c.node.layout?.min_width:c.node.layout?.min_height,total,0)),maximum=children.map(c=>bound_px(row?c.node.layout?.max_width:c.node.layout?.max_height,total,16777216));
 for(let i=0;i<sizes.length;i++)sizes[i]=Math.max(minimum[i]??0,Math.min(maximum[i]??16777216,sizes[i]??0));
 for(let pass=0;pass<=children.length;pass++){const free=space-sizes.reduce((n,s)=>n+s,0);if(Math.abs(free)<1/128)break;const weights=children.map((c,i)=>frozen.has(i)?0:free>=0?c.node.layout?.grow??0:(c.node.layout?.shrink??default_shrink)*(bases[i]??0));const sum=weights.reduce((a,b)=>a+b,0);if(!sum)break;let clamped=false;for(let i=0;i<children.length;i++){if(frozen.has(i))continue;const proposed=(sizes[i]??0)+free*(weights[i]??0)/sum;const bounded=Math.max(minimum[i]??0,Math.min(maximum[i]??16777216,proposed));sizes[i]=bounded;if(bounded!==proposed){frozen.add(i);clamped=true;}}if(!clamped)break;}
 const rounded=sizes.map(s=>Math.floor(s*64)/64);let units=Math.max(0,Math.round((sizes.reduce((a,b)=>a+b,0)-rounded.reduce((a,b)=>a+b,0))*64));for(let i=0;i<rounded.length&&units>0;i++){if((rounded[i]??0)+1/64<=(maximum[i]??16777216)){rounded[i]=(rounded[i]??0)+1/64;units--;}}return rounded;
}
const definite=(v:unknown):boolean=>v!==undefined&&v!=="auto";
/** Main-axis flex basis. `basis: 0` without grow is treated as auto (section 10.4), so a zero basis cannot collapse a non-growing child. */
function basis_size(c:MeasuredNode,main:number,row:boolean):number{const lay=c.node.layout,natural=row?c.size.width:c.size.height;if(lay?.basis===0&&!((lay.grow??0)>0))return natural;return resolve_length(lay?.basis,main,natural);}
const ratio_of=(c:MeasuredNode):number=>{const r=c.node.layout?.aspect_ratio;return r!==undefined&&r>0?r:0;};
/** aspect_ratio child whose main size comes from its (stretched) cross size: main length auto, no basis, no grow, cross auto. */
const main_from_cross=(c:MeasuredNode,row:boolean,stretch:boolean):boolean=>{const lay=c.node.layout;return ratio_of(c)>0&&stretch&&!definite(row?lay?.width:lay?.height)&&!definite(row?lay?.height:lay?.width)&&(lay?.basis===undefined||lay.basis==="auto")&&!((lay?.grow??0)>0);};
/** Layout complete coherent rectangles and clamp persistent scroll offsets. */
export function layout_tree(root:MeasuredNode,bounds:Rect,scroll:Map<string,ScrollOffset>,clip_bounds:Rect=bounds,measure?: (node:NodeDefinition,available:{width:number;height:number},allocated?:{width?:number;height?:number})=>MeasuredNode):readonly LayoutBox[]{
 const out:LayoutBox[]=[];const walk=(m:MeasuredNode,b:Rect,clip:Rect):void=>{const at=out.length;out.push({measured:m,bounds:b,clip:intersect(clip,b)});const l=m.node.layout,p=padding(l?.padding),row=l?.direction==="row",gap=l?.gap??0;const inner={x:b.x+p.left,y:b.y+p.top,width:Math.max(0,b.width-p.left-p.right),height:Math.max(0,b.height-p.top-p.bottom)};const main=row?inner.width:inner.height,cross=row?inner.height:inner.width;const flow=m.children.filter(c=>!is_absolute(c.node));
 // Scroll containers never squeeze their children: shrink defaults to 0 inside overflow scroll (section 10.4).
 const default_shrink=l?.overflow==="scroll"?0:1;const mm=(c:MeasuredNode):number=>row?c.margin.left+c.margin.right:c.margin.top+c.margin.bottom,mc=(c:MeasuredNode):number=>row?c.margin.top+c.margin.bottom:c.margin.left+c.margin.right,ms=(c:MeasuredNode):number=>row?c.margin.left:c.margin.top,mcs=(c:MeasuredNode):number=>row?c.margin.top:c.margin.left;
 const bounded_basis=(c:MeasuredNode):number=>{const base=basis_size(c,main,row);return l?.wrap?Math.max(bound_px(row?c.node.layout?.min_width:c.node.layout?.min_height,main,0),Math.min(bound_px(row?c.node.layout?.max_width:c.node.layout?.max_height,main,16777216),base)):base;};
 const from_cross=(c:MeasuredNode,stretch:boolean):boolean=>!l?.wrap&&main_from_cross(c,row,stretch);
 const lines:MeasuredNode[][]=[[]];let used=0;
 for(const child of flow){const size=bounded_basis(child)+mm(child);const last=lines[lines.length-1] as MeasuredNode[];if(l?.wrap&&last.length&&used+gap+size>main){lines.push([child]);used=size;}else{last.push(child);used+=size+(last.length>1?gap:0);}}
 const align_stretch=(l?.align??"stretch")==="stretch";const line_cross=lines.map(line=>l?.wrap?line.reduce((n,c)=>Math.max(n,(row?c.size.height:c.size.width)+mc(c)),0):cross);let cross_cursor=0;const positioned:{m:MeasuredNode;b:Rect;end_x:number;end_y:number}[]=[];
 for(let li=0;li<lines.length;li++){const line=lines[li]??[];let lc=line_cross[li]??0;const cross_stretch=(c:MeasuredNode):boolean=>align_stretch&&!definite(row?c.node.layout?.height:c.node.layout?.width);
  const bases=line.map(c=>from_cross(c,cross_stretch(c))?Math.max(0,(row?Math.max(0,lc-mc(c))*ratio_of(c):Math.max(0,lc-mc(c))/ratio_of(c))):bounded_basis(c));
  const margins=line.reduce((n,c)=>n+mm(c),0);const sizes=allocate(line,bases,Math.max(0,main-gap*Math.max(0,line.length-1)-margins),row,main,default_shrink);if(l?.wrap&&measure){for(let i=0;i<line.length;i++){const c=line[i];if(c&&(c.node.layout?.wrap||text_wrap_mode(c.node)==="word"||text_wrap_mode(c.node)==="char"))line[i]=measure(c.node,{width:inner.width,height:inner.height},row?{width:sizes[i]??0}:{height:sizes[i]??0});}}if(l?.wrap){lc=line.reduce((extent,c,i)=>{const cl=c.node.layout,ratio=ratio_of(c);let natural=row?c.size.height:c.size.width;if(ratio>0&&!definite(row?cl?.height:cl?.width))natural=row?(sizes[i]??0)/ratio:(sizes[i]??0)*ratio;natural=Math.max(bound_px(row?cl?.min_height:cl?.min_width,cross,0),Math.min(bound_px(row?cl?.max_height:cl?.max_width,cross,16777216),natural));return Math.max(extent,natural+mc(c));},0);}const free=Math.max(0,main-sizes.reduce((a,b)=>a+b,0)-margins-gap*Math.max(0,line.length-1));let cursor=l?.justify==="center"?free/2:l?.justify==="end"?free:0;const spacing=gap+(l?.justify==="space_between"&&line.length>1?free/(line.length-1):0);
  for(let i=0;i<line.length;i++){const child=line[i];if(!child)continue;const size=sizes[i]??0;const avail_cross=Math.max(0,lc-mc(child));const natural=row?child.size.height:child.size.width;const stretch=cross_stretch(child);
   let target=stretch?avail_cross:natural;const ratio=ratio_of(child);if(ratio>0&&!definite(row?child.node.layout?.height:child.node.layout?.width)&&!from_cross(child,stretch))target=row?size/ratio:size*ratio;
   const cs=Math.max(bound_px(row?child.node.layout?.min_height:child.node.layout?.min_width,cross,0),Math.min(bound_px(row?child.node.layout?.max_height:child.node.layout?.max_width,cross,16777216),target));const shift=l?.align==="center"?(avail_cross-cs)/2:l?.align==="end"?avail_cross-cs:0;cursor+=ms(child);
   const rect:Rect=row?{x:snap(inner.x+cursor),y:snap(inner.y+cross_cursor+mcs(child)+shift),width:size,height:snap(cs)}:{x:snap(inner.x+cross_cursor+mcs(child)+shift),y:snap(inner.y+cursor),width:snap(cs),height:size};
   positioned.push({m:child,b:rect,end_x:rect.x+rect.width+child.margin.right-inner.x,end_y:rect.y+rect.height+child.margin.bottom-inner.y});cursor+=size+(row?child.margin.right:child.margin.bottom)+spacing;}cross_cursor+=lc+gap;}
 const extent_x=positioned.reduce((n,c)=>Math.max(n,c.end_x),inner.width),extent_y=positioned.reduce((n,c)=>Math.max(n,c.end_y),inner.height);const offset=scroll.get(m.node.id)??{x:0,y:0};offset.x=l?.overflow==="scroll"?Math.max(0,Math.min(offset.x,extent_x-inner.width)):0;offset.y=l?.overflow==="scroll"?Math.max(0,Math.min(offset.y,extent_y-inner.height)):0;scroll.set(m.node.id,offset);if(l?.overflow==="scroll")out[at]={...(out[at] as LayoutBox),scroll:{extent_x,extent_y,inner_width:inner.width,inner_height:inner.height,offset_x:offset.x,offset_y:offset.y}};// Paint order: stable by z over all children; flow children scroll with the content, absolute ones stay on the parent box.
 const entries:{m:MeasuredNode;b:Rect;c:Rect;z:number}[]=[];let next=0;for(const child of m.children){if(is_absolute(child.node)){const r=absolute_rect(child,b);entries.push({m:child,b:r,c:intersect(clip,b),z:child.node.layout?.z??0});}else{const item=positioned[next++];if(item)entries.push({m:item.m,b:{...item.b,x:snap(item.b.x-offset.x),y:snap(item.b.y-offset.y)},c:intersect(clip,inner),z:child.node.layout?.z??0});}}
 const ordered=entries.some(e=>e.z!==0)?entries.map((e,index)=>({e,index})).sort((a,b2)=>a.e.z-b2.e.z||a.index-b2.index).map(x=>x.e):entries;for(const e of ordered)walk(e.m.node.layout?.wrap&&measure?measure(e.m.node,is_absolute(e.m.node)?{width:b.width,height:b.height}:{width:inner.width,height:inner.height},{width:e.b.width,height:e.b.height}):e.m,e.b,e.c);};walk(root,bounds,clip_bounds);return out;
}
