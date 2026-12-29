import type { DrawPrimitive, Result, ThemeTokens } from '@smoothie-control/contracts';
import { success, failure } from '../result';
/** Core output colors are resolved hex (#rrggbb or #rrggbbaa, opacity already folded into alpha); canvas silently keeps its previous style for anything else. */
const COLOR=/^#(?:[0-9a-fA-F]{3,4}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/;
const DEGREES=Math.PI/180;
const MAX_ABS=1e7;
type Context=CanvasRenderingContext2D;
type Point={readonly x:number;readonly y:number};
const valid_color=(value:unknown):value is string=>typeof value==='string'&&(value==='transparent'||COLOR.test(value));
const finite=(value:unknown):boolean=>typeof value==='number'&&Number.isFinite(value)&&Math.abs(value)<=MAX_ABS;
/** Angles are degrees clockwise from +x in screen space, the same direction canvas uses with a y-down transform. A sweep of 360 degrees or more is a full turn; a negative sweep runs counter-clockwise. */
function sweep_of(start:number|undefined,end:number|undefined,default_end:number):{from:number;to:number;full:boolean;reverse:boolean}{
 const s=start??0,e=end??default_end,sweep=e-s;
 return {from:s*DEGREES,to:e*DEGREES,full:Math.abs(sweep)>=360,reverse:sweep<0};
}
/** Twice the signed area (y-down screen space); the sign is the winding of the triangle. */
const winding_of=(points:readonly Point[]):number=>{let area=0;for(let index=0;index<points.length;index++){const a=points[index]!,b=points[(index+1)%points.length]!;area+=a.x*b.y-b.x*a.y;}return area;};
function trace_points(context:Context,points:readonly Point[],closed:boolean):void{
 points.forEach((point,index)=>{if(index===0)context.moveTo(point.x,point.y);else context.lineTo(point.x,point.y);});
 if(closed)context.closePath();
}
/** Declarative drawing only; package strings are never executable canvas code. Draws the final primitives the core emits. */
export function draw_primitives(input:{context:Context;primitives:readonly DrawPrimitive[];theme:ThemeTokens;max_primitives:number;image:(path:string)=>CanvasImageSource|undefined}):Result<void>{
 const {context,primitives,theme}=input;if(primitives.length>input.max_primitives)return failure('draw_limit','Canvas primitive count exceeds host limit.',false);
 let batch_color:string|undefined;
 const flush_triangles=():void=>{if(batch_color===undefined)return;context.fillStyle=batch_color;context.fill();batch_color=undefined;};
 context.save();try{
  for(const primitive of primitives){
   for(const key in primitive){
    if(!Object.prototype.hasOwnProperty.call(primitive,key))continue;
    const value:unknown=(primitive as Readonly<Record<string,unknown>>)[key];
    if(typeof value==='number'&&!finite(value))return failure('draw_geometry','Canvas geometry is invalid.',false);
   }
   const {color,from,to}=primitive as {color?:string;from?:string;to?:string};
   if((color!==undefined&&!valid_color(color))||(from!==undefined&&!valid_color(from))||(to!==undefined&&!valid_color(to)))
    return failure('draw_color','Canvas color is not a resolved hex color.',false);
   if('points' in primitive){if(primitive.points.length>input.max_primitives)return failure('draw_limit','Canvas point count exceeds host limit.',false);if(primitive.points.some(point=>!finite(point.x)||!finite(point.y)))return failure('draw_geometry','Canvas point is invalid.',false);}
   // Consecutive triangles of one color are one path (see the triangle case); anything else ends that batch first.
   if(primitive.kind!=='triangle'||batch_color!==primitive.color){flush_triangles();context.beginPath();}
   switch(primitive.kind){
    case 'rect':case 'rounded_rect':{
     context.fillStyle=primitive.color;const width=Math.max(0,primitive.width),height=Math.max(0,primitive.height);
     if(primitive.kind==='rounded_rect')context.roundRect(primitive.x,primitive.y,width,height,Math.max(0,primitive.radius??0));else context.rect(primitive.x,primitive.y,width,height);
     context.fill();break;
    }
    case 'line':case 'polyline':{
     context.strokeStyle=primitive.color;context.lineWidth=Math.max(0,primitive.width);context.lineCap='butt';context.lineJoin='miter';context.miterLimit=4;
     trace_points(context,primitive.points,primitive.closed===true);context.stroke();break;
    }
    case 'circle':context.fillStyle=primitive.color;context.arc(primitive.x,primitive.y,Math.max(0,primitive.radius),0,Math.PI*2);context.fill();break;
    case 'arc':{
     // A filled pie: center, edge, sweep, back to the center.
     const {from,to,full,reverse}=sweep_of(primitive.start_angle,primitive.end_angle,360),radius=Math.max(0,primitive.radius);context.fillStyle=primitive.color;
     if(full)context.arc(primitive.x,primitive.y,radius,0,Math.PI*2);
     else{context.moveTo(primitive.x,primitive.y);context.arc(primitive.x,primitive.y,radius,from,to,reverse);context.closePath();}
     context.fill();break;
    }
    case 'ring':{
     // `radius` is the outer radius; stroking the mid-line keeps the band inside [radius - thickness, radius].
     const thickness=Math.min(Math.max(0,primitive.thickness),Math.max(0,primitive.radius)),middle=Math.max(0,primitive.radius-thickness/2),{from,to,full,reverse}=sweep_of(primitive.start_angle,primitive.end_angle,360);
     context.strokeStyle=primitive.color;context.lineWidth=thickness;context.lineCap='butt';
     if(full)context.arc(primitive.x,primitive.y,middle,0,Math.PI*2);else context.arc(primitive.x,primitive.y,middle,from,to,reverse);
     context.stroke();break;
    }
    case 'ellipse':context.fillStyle=primitive.color;context.ellipse(primitive.x,primitive.y,Math.max(0,primitive.rx),Math.max(0,primitive.ry),0,0,Math.PI*2);context.fill();break;
    case 'triangle':{
     // Tessellated shapes are many adjacent triangles. Filling each one separately antialiases every shared edge twice (two partial coverages that do not add up to full), which leaves faint seams. Consecutive triangles of the same color are therefore added to ONE path and filled once: the rasterizer then sees the union, so interior edges vanish, for translucent colors too. All sub-paths get the same winding, because under the non-zero rule two overlapping triangles of opposite winding would cancel into a hole.
     const forward=winding_of(primitive.points)>=0;
     trace_points(context,forward?primitive.points:[...primitive.points].reverse(),true);batch_color=primitive.color;
     break;
    }
    case 'gradient_rect':{
     const width=Math.max(0,primitive.width),height=Math.max(0,primitive.height);
     const gradient=primitive.direction==='vertical'?context.createLinearGradient(primitive.x,primitive.y,primitive.x,primitive.y+height):context.createLinearGradient(primitive.x,primitive.y,primitive.x+width,primitive.y);
     gradient.addColorStop(0,primitive.from);gradient.addColorStop(1,primitive.to);context.fillStyle=gradient;context.fillRect(primitive.x,primitive.y,width,height);break;
    }
    case 'text':{
     const style=theme.text[primitive.text_role??'body']??{size:16,weight:400,line_height:1.4};
     context.font=`${style.weight} ${style.size}px system-ui,sans-serif`;context.fillStyle=primitive.color;
     context.textAlign=primitive.anchor==='middle'?'center':primitive.anchor==='end'?'end':'start';context.textBaseline=primitive.baseline??'alphabetic';
     context.fillText(primitive.text,primitive.x,primitive.y);break;
    }
    case 'image':{const image=input.image(primitive.asset);if(image)context.drawImage(image,primitive.x,primitive.y,Math.max(0,primitive.width),Math.max(0,primitive.height));break;}
   }
  }
  flush_triangles();return success(undefined);
 }finally{context.restore();}
}
