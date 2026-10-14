import type { DrawPrimitive, Result, ThemeTokens } from '@smoothie-control/contracts';
import { success, failure } from '../result';
/** Declarative drawing only; package strings are never executable canvas code. */
export function draw_primitives(input:{context:CanvasRenderingContext2D;primitives:readonly DrawPrimitive[];theme:ThemeTokens;max_primitives:number;image:(path:string)=>CanvasImageSource|undefined}):Result<void>{
 const {context,primitives,theme}=input;if(primitives.length>input.max_primitives)return failure('draw_limit','Canvas primitive count exceeds host limit.',false);
 context.save();try{
  for(const primitive of primitives){
   const numbers=Object.values(primitive).filter((value):value is number=>typeof value==='number');if(numbers.some(value=>!Number.isFinite(value)||Math.abs(value)>1e7))return failure('draw_geometry','Canvas geometry is invalid.',false);
   context.beginPath();
   switch(primitive.kind){
    case 'rect':case 'rounded_rect':context.fillStyle=primitive.color;if(primitive.kind==='rounded_rect')context.roundRect(primitive.x,primitive.y,Math.max(0,primitive.width),Math.max(0,primitive.height),Math.max(0,primitive.radius??0));else context.rect(primitive.x,primitive.y,Math.max(0,primitive.width),Math.max(0,primitive.height));context.fill();break;
    case 'line':case 'polyline':if(primitive.points.length>input.max_primitives)return failure('draw_limit','Canvas point count exceeds host limit.',false);context.strokeStyle=primitive.color;context.lineWidth=Math.max(0,primitive.width);for(const [index,point]of primitive.points.entries()){if(!Number.isFinite(point.x)||!Number.isFinite(point.y))return failure('draw_geometry','Canvas point is invalid.',false);if(index===0)context.moveTo(point.x,point.y);else context.lineTo(point.x,point.y);}context.stroke();break;
    case 'circle':case 'arc':context.fillStyle=primitive.color;context.arc(primitive.x,primitive.y,Math.max(0,primitive.radius),primitive.start_angle??0,primitive.end_angle??Math.PI*2);context.fill();break;
    case 'text':{const style=theme.text[primitive.text_role??'body']??{size:16,weight:400,line_height:1.4};context.font=`${style.weight} ${style.size}px system-ui,sans-serif`;context.fillStyle=primitive.color;context.fillText(primitive.text,primitive.x,primitive.y);break;}
    case 'image':{const image=input.image(primitive.asset);if(image)context.drawImage(image,primitive.x,primitive.y,Math.max(0,primitive.width),Math.max(0,primitive.height));break;}
   }
  }
  return success(undefined);
 }finally{context.restore();}
}
