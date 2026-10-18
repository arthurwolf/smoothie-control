import {failure,success,type Insets,type NodeDefinition,type Rect,type Result,type Viewport} from "@smoothie-control/contracts";
/** Quantize to portable logical 1/64 units. */
export function snap(value:number):number{return Math.max(-16777216,Math.min(16777216,Math.floor(value*64+0.5)/64));}
/** Rectangular clip intersection never produces negative extents. */
export function intersect(a:Rect,b:Rect):Rect{const x=Math.max(a.x,b.x),y=Math.max(a.y,b.y);return {x:snap(x),y:snap(y),width:snap(Math.max(0,Math.min(a.x+a.width,b.x+b.width)-x)),height:snap(Math.max(0,Math.min(a.y+a.height,b.y+b.height)-y))};}
/** Hit tests use half-open edges to avoid double hits at shared boundaries. */
export function contains(rect:Rect,x:number,y:number):boolean{return x>=rect.x&&y>=rect.y&&x<rect.x+rect.width&&y<rect.y+rect.height;}
/** Strict viewport contract; host dimensions cannot inject NaN geometry. */
export function validate_viewport(v:Viewport):Result<Viewport>{if(![v.width,v.height,v.scale,v.density,v.safe_insets.top,v.safe_insets.right,v.safe_insets.bottom,v.safe_insets.left].every(n=>Number.isFinite(n)&&n>=0&&n<=16777216)||v.scale===0||v.density===0||!["round","rect"].includes(v.shape)||!["portrait","landscape"].includes(v.orientation))return failure("invalid_config","Invalid viewport");return success(Object.freeze({...v,safe_insets:Object.freeze({...v.safe_insets})}));}
/** Round screens default to an inscribed safe rectangle plus adapter circle clipping. */
export function safe_rect(viewport:Viewport,outer=false):Rect{const i=viewport.safe_insets;const inset={x:i.left,y:i.top,width:Math.max(0,viewport.width-i.left-i.right),height:Math.max(0,viewport.height-i.top-i.bottom)};if(viewport.shape!=="round"||outer)return inset;const side=Math.min(viewport.width,viewport.height)/Math.SQRT2;return intersect(inset,{x:(viewport.width-side)/2,y:(viewport.height-side)/2,width:side,height:side});}
/** Normalize padding without introducing platform CSS behavior. */
export function padding(value:number|Insets|undefined):Insets{return typeof value==="number"?{top:value,right:value,bottom:value,left:value}:value??{top:0,right:0,bottom:0,left:0};}

/** components-v0.1 section 7: absolute and overlay nodes leave the flex flow. */
export const is_absolute=(node:NodeDefinition):boolean=>node.layout?.position==="absolute"||node.layout?.overlay===true;
