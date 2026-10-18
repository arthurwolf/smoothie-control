import {DEFAULT_LIMITS,type BindingExpression,type ComponentOrigin,type DrawItem,type DrawPrimitive,type FitMode,type JsonValue,type Limits,type Result,type ScError,type ThemeTokens} from "@smoothie-control/contracts";
import {evaluate_binding,type BindingSnapshot,type BoundValue} from "../state/binding_evaluator.ts";
import {format_hex,mix_rgba,parse_hex} from "../state/binding_functions.ts";
import {scalar_text} from "../state/number_format.ts";
import {snap} from "../layout/geometry.ts";
import {apply,arc_points,arc_segments,axis_aligned,bounds_of,circle_segments,clip_polygon,clip_segment,compose,dash_polyline,IDENTITY,inside_convex,length_scale,make_transform,signed_area2,triangulate,type Affine,type Pt} from "./draw_geometry.ts";
import {flatten_path} from "./path_data.ts";
import {part_color,resolve_color,with_alpha} from "./part_style.ts";
/**
 * Draw vocabulary evaluation (components-v0.1 section 3): evaluates expressions, repeat/if, groups and transforms and
 * flattens everything to the closed output vocabulary rect rounded_rect line polyline circle arc ring ellipse triangle
 * gradient_rect text image. Coordinates are node-local; angles are degrees (0 = +x, clockwise on screen).
 */
export interface DrawEnv {
 readonly limits:Limits;readonly theme:ThemeTokens;readonly snapshot:BindingSnapshot;readonly box:{readonly width:number;readonly height:number};
 readonly view_box?:readonly [number,number,number,number];readonly fit?:FitMode;
 /** Resolved node foreground; the draw color word `current` means this color. */
 readonly foreground:string;readonly component?:ComponentOrigin;readonly component_state?:Readonly<Record<string,JsonValue>>;
 readonly parse:(text:string)=>Result<BindingExpression>;readonly node_id:string;readonly locals?:Readonly<Record<string,number>>;
}
export interface DrawEvalResult {readonly primitives:DrawPrimitive[];readonly diagnostics:ScError[];readonly unknown:boolean}
type Obj=Readonly<Record<string,unknown>>;
/** Base transform from node-box space to drawing space (view_box + fit). Also used to map pointer coordinates back. */
export function view_transform(box:{readonly width:number;readonly height:number},view_box?:readonly [number,number,number,number],fit:FitMode="meet"):Affine{
 if(!view_box)return IDENTITY;const [vx,vy,vw,vh]=view_box;if(fit==="none")return {a:1,b:0,c:0,d:1,e:-vx,f:-vy,sim:true,rot:0,s:1};
 if(fit==="stretch"){const sx=box.width/vw,sy=box.height/vh;return {a:sx,b:0,c:0,d:sy,e:-vx*sx,f:-vy*sy,sim:sx===sy,rot:0,s:sx};}
 const kx=box.width/vw,ky=box.height/vh,s=fit==="slice"?Math.max(kx,ky):Math.min(kx,ky);return {a:s,b:0,c:0,d:s,e:(box.width-vw*s)/2-vx*s,f:(box.height-vh*s)/2-vy*s,sim:true,rot:0,s};
}
interface Frame {readonly T:Affine;readonly clips:readonly (readonly Pt[])[];readonly alpha:number;readonly depth:number}
const FILLABLE=new Set(["rect","rounded_rect","circle","ellipse","arc","ring","polygon","triangle","path"]);
const lim=(limits:Limits,key:keyof Limits):number=>limits[key] ?? DEFAULT_LIMITS[key];
export function evaluate_draw(items:readonly DrawItem[],env:DrawEnv):DrawEvalResult{
 const limits=env.limits,out:DrawPrimitive[]=[],diagnostics:ScError[]=[];
 const max_out=lim(limits,"max_draw_primitives"),max_ops=lim(limits,"max_draw_operations"),max_depth=lim(limits,"max_group_depth"),max_repeat=lim(limits,"max_repeat_count"),max_points=lim(limits,"max_flattened_points"),max_segments=lim(limits,"max_path_segments");
 let ops=0,stopped=false,unknown=false;const triangulation={left:max_ops};
 const diag=(code:string,message:string,path:string):void=>{if(diagnostics.length<16)diagnostics.push({code,message,retryable:false,path:`${env.node_id}.${path}`});};
 const stop=(message:string,path:string):void=>{if(!stopped)diag("limit_exceeded",message,path);stopped=true;};
 const charge=(n:number,path:string):boolean=>{ops+=n;if(ops>max_ops){stop("Draw operation budget exceeded",path);return false;}return true;};
 const run=(text:string,locals:Readonly<Record<string,number>>,path:string):BoundValue=>{if(!charge(1,path))return {known:false,reason:{code:"limit_exceeded",message:"Draw operation budget exceeded",retryable:false}};const parsed=env.parse(text.slice(1));if(!parsed.ok)return {known:false,reason:parsed.error};return evaluate_binding(parsed.value,env.snapshot,limits,{theme:env.theme,locals,...(env.component_state?{component:env.component_state}:{})});};
 const emit=(p:DrawPrimitive,path:string):void=>{if(stopped)return;if(out.length>=max_out){stop("Draw primitive budget exceeded",path);return;}out.push(p);};
 const sp=(p:Pt):{x:number;y:number}=>({x:snap(p.x),y:snap(p.y)});
 const view=view_transform(env.box,env.view_box,env.fit);
 const base_locals:Record<string,number>={w:env.view_box?env.view_box[2]:env.box.width,h:env.view_box?env.view_box[3]:env.box.height,...env.locals};
 const inside_all=(clips:readonly (readonly Pt[])[],points:readonly Pt[]):boolean=>clips.every(c=>points.every(p=>inside_convex(p,c)));
 const box_corners=(x0:number,y0:number,x1:number,y1:number):Pt[]=>[{x:x0,y:y0},{x:x1,y:y0},{x:x1,y:y1},{x:x0,y:y1}];

 function fill_poly(frame:Frame,poly:readonly Pt[],color:string,path:string):void{
  if(poly.length<3||stopped)return;const result=triangulate(poly,triangulation);if(!result.ok)diag("limit_exceeded","Polygon could not be fully triangulated (self-intersecting or too complex)",path);
  for(const tri of result.triangles){let pieces:Pt[]=[...tri];for(const clip of frame.clips){pieces=clip_polygon(pieces,clip);if(pieces.length<3)break;}if(pieces.length<3)continue;for(let i=1;i<pieces.length-1;i++){const a=sp(pieces[0] as Pt),b=sp(pieces[i] as Pt),c=sp(pieces[i+1] as Pt);if((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)===0)continue;emit({kind:"triangle",points:[a,b,c],color},path);}}
 }
 function fill_circle(frame:Frame,c:Pt,r:number,color:string,path:string):void{
  if(r<=0)return;if(inside_all(frame.clips,box_corners(c.x-r,c.y-r,c.x+r,c.y+r)))emit({kind:"circle",x:snap(c.x),y:snap(c.y),radius:snap(r),color},path);else fill_poly(frame,arc_points(c.x,c.y,r,r,0,360,circle_segments(r)).slice(0,-1),color,path);
 }
 function clip_polyline(frame:Frame,points:readonly Pt[]):Pt[][]{
  let runs:Pt[][]=[points.slice()];
  for(const clip of frame.clips){const next:Pt[][]=[];for(const run_points of runs){let current:Pt[]|undefined;for(let i=0;i+1<run_points.length;i++){const seg=clip_segment(run_points[i] as Pt,run_points[i+1] as Pt,clip);if(!seg){if(current)next.push(current);current=undefined;continue;}const last=current?.[current.length-1];if(current&&last&&last.x===seg[0].x&&last.y===seg[0].y)current.push(seg[1]);else{if(current)next.push(current);current=[seg[0],seg[1]];}}if(current)next.push(current);}runs=next;}
  return runs;
 }
 function stroke_line(frame:Frame,points:readonly Pt[],closed:boolean,color:string,width:number,dash:readonly [number,number]|undefined,cap:string,join:string,path:string):void{
  if(width<=0||points.length<2||stopped)return;const wd=snap(width);
  const base=closed?[...points,points[0] as Pt]:points.slice();let pieces:Pt[][];
  if(dash){const d=dash_polyline(base,dash[0],dash[1],Math.max(0,max_out-out.length));if(!d){stop("Dash pattern produces too many pieces",path);return;}pieces=d;}else pieces=[base];
  for(const piece of pieces){if(piece.length<2)continue;let pts=piece;
   if(cap==="square"&&!(closed&&!dash)){const a=pts[0] as Pt,b=pts[1] as Pt,y=pts[pts.length-1] as Pt,z=pts[pts.length-2] as Pt;const ext=(p:Pt,q:Pt):Pt=>{const dx=p.x-q.x,dy=p.y-q.y,len=Math.sqrt(dx*dx+dy*dy);return len===0?p:{x:p.x+dx/len*width/2,y:p.y+dy/len*width/2};};pts=[ext(a,b),...pts.slice(1,-1),ext(y,z)];}
   const whole=closed&&!dash&&frame.clips.length===0&&points.length>=3;
   const runs=whole?[points.slice()]:clip_polyline(frame,pts);
   for(const r of runs){if(r.length<2)continue;const sp_points=r.map(sp);if(whole)emit({kind:"polyline",points:sp_points,color,width:wd,closed:true},path);else emit({kind:r.length===2?"line":"polyline",points:sp_points,color,width:wd},path);}
   if(cap==="round"&&!(closed&&!dash)){fill_circle(frame,pts[0] as Pt,width/2,color,path);fill_circle(frame,pts[pts.length-1] as Pt,width/2,color,path);}
   if(join==="round"&&pts.length>2&&pts.length<=64)for(let i=1;i<pts.length-1;i++)fill_circle(frame,pts[i] as Pt,width/2,color,path);
  }
 }

 function leaf(item:Obj,kind:string,frame:Frame,locals:Readonly<Record<string,number>>,path:string):void{
  let failed=false;const fail=(message:string,code="invalid_content"):void=>{failed=true;diag(code,message,path);};
  const unknown_field=(key:string,reason:ScError):void=>{failed=true;unknown=true;diag("unknown_value",`${key}: ${reason.message}`,path);};
  const value_of=(key:string,v:unknown):JsonValue|undefined=>{if(typeof v==="string"&&v.startsWith("=")){const r=run(v,locals,path);if(!r.known){unknown_field(key,r.reason);return undefined;}return r.value;}return v as JsonValue;};
  const num=(key:string,fallback?:number,nonneg=false):number|undefined=>{const raw=item[key];if(raw===undefined)return fallback;const v=value_of(key,raw);if(v===undefined)return undefined;if(typeof v!=="number"||!Number.isFinite(v)||Math.abs(v)>16777216||nonneg&&v<0){fail(`${key} must be a${nonneg?" non-negative":""} bounded number`);return undefined;}return v;};
  const text=(key:string):string|undefined=>{const raw=item[key];if(raw===undefined)return undefined;const v=value_of(key,raw);if(v===undefined)return undefined;const t=scalar_text(v);if(t===undefined){fail(`${key} must be text`);return undefined;}return t;};
  const colour=(key:string):string|undefined=>{const raw=item[key];if(raw===undefined)return undefined;let t=raw as string;if(typeof raw==="string"&&raw.startsWith("=")){const v=value_of(key,raw);if(v===undefined)return undefined;if(typeof v!=="string"){fail(`${key} must produce a color`);return undefined;}t=v;}if(typeof t!=="string"){fail(`${key} must be a color`);return undefined;}if(t==="none")return "none";if(t==="current")return env.foreground;if(t.startsWith("part:")){const c=part_color(env.component,env.theme,t);if(c===undefined){fail(`Unknown part color ${t}`);return undefined;}return c;}return resolve_color(env.theme,t);};
  const point_list=(minimum:number):Pt[]|undefined=>{const raw=item.points;if(!Array.isArray(raw)||raw.length<minimum){fail("points are missing");return undefined;}const pts:Pt[]=[];for(const p of raw as Obj[]){const px=value_of("points.x",p.x),py=value_of("points.y",p.y);if(typeof px!=="number"||typeof py!=="number"||!Number.isFinite(px)||!Number.isFinite(py)){if(px!==undefined&&py!==undefined)fail("point coordinates must be numbers");return undefined;}pts.push({x:px,y:py});}return pts;};
  if(!charge(1,path))return;
  const alpha=frame.alpha*(num("opacity",1)??1),a=alpha<0?0:alpha>1?1:alpha;
  const sw=kind==="line"||kind==="polyline"?num("stroke_width",num("width",1,true),true):num("stroke_width",1,true);
  let fill=colour("fill"),stroke=colour("stroke");const legacy=colour("color");
  if(kind==="line"||kind==="polyline"){if(stroke===undefined)stroke=legacy;fill=undefined;}else if(FILLABLE.has(kind)){if(fill===undefined&&legacy!==undefined)fill=legacy;if(fill===undefined&&stroke===undefined)fill=env.foreground;}else if(kind==="text"){if(fill===undefined)fill=legacy??env.foreground;}
  if(fill==="none")fill=undefined;if(stroke==="none")stroke=undefined;
  const fill_color=fill!==undefined?with_alpha(fill,a):undefined,stroke_color=stroke!==undefined?with_alpha(stroke,a):undefined;
  const ls=length_scale(frame.T),T=frame.T,tp=(p:Pt):Pt=>apply(T,p);
  const dash_raw=item.dash;let dash:[number,number]|undefined;
  if(Array.isArray(dash_raw)&&dash_raw.length===2){const on=value_of("dash",dash_raw[0]),off=value_of("dash",dash_raw[1]);if(typeof on==="number"&&typeof off==="number"&&on>0&&off>=0)dash=[on*ls,off*ls];else if(on!==undefined&&off!==undefined)fail("dash needs [on > 0, off >= 0]");}
  const cap=typeof item.cap==="string"?item.cap:"butt",join=typeof item.join==="string"?item.join:"miter";
  const sw_dev=(sw??1)*ls;
  const device_outline=(local:readonly Pt[]):Pt[]=>local.map(tp);
  const stroke_shape=(local:readonly Pt[],closed:boolean):void=>{if(stroke_color!==undefined&&sw!==undefined)stroke_line(frame,device_outline(local),closed,stroke_color,sw_dev,dash,cap,join,path);};
  const fill_shape=(local:readonly Pt[]):void=>{if(fill_color!==undefined)fill_poly(frame,device_outline(local),fill_color,path);};
  switch(kind){
   case "rect":case "rounded_rect":{
    const x=num("x"),y=num("y"),w=num("width",undefined,true),h=num("height",undefined,true),radius=kind==="rounded_rect"?num("radius",0,true):0;if(failed||x===undefined||y===undefined||w===undefined||h===undefined||radius===undefined)return;
    const r=Math.min(radius,w/2,h/2),local=rect_outline(x,y,w,h,r,ls);
    if(fill_color!==undefined){const c0=tp({x,y}),c1=tp({x:x+w,y:y+h}),x0=Math.min(c0.x,c1.x),x1=Math.max(c0.x,c1.x),y0=Math.min(c0.y,c1.y),y1=Math.max(c0.y,c1.y);
     if(axis_aligned(T)&&(r===0||T.sim)&&inside_all(frame.clips,box_corners(x0,y0,x1,y1))){const sx0=snap(x0),sy0=snap(y0),sw2=snap(x1)-sx0,sh2=snap(y1)-sy0;if(r===0)emit({kind:"rect",x:sx0,y:sy0,width:sw2,height:sh2,color:fill_color},path);else emit({kind:"rounded_rect",x:sx0,y:sy0,width:sw2,height:sh2,color:fill_color,radius:snap(r*T.s)},path);}
     else fill_shape(local);}
    stroke_shape(local,true);return;}
   case "circle":{
    const x=num("x"),y=num("y"),r=num("radius",undefined,true);if(failed||x===undefined||y===undefined||r===undefined)return;const c=tp({x,y}),rd=r*ls;
    if(fill_color!==undefined){if(T.sim)fill_circle(frame,c,rd,fill_color,path);else fill_shape(arc_points(x,y,r,r,0,360,circle_segments(rd)).slice(0,-1));}
    if(stroke_color!==undefined&&sw!==undefined){if(!dash&&T.sim&&inside_all(frame.clips,box_corners(c.x-rd-sw_dev,c.y-rd-sw_dev,c.x+rd+sw_dev,c.y+rd+sw_dev))){const outer=rd+sw_dev/2;emit({kind:"ring",x:snap(c.x),y:snap(c.y),radius:snap(outer),thickness:snap(Math.min(sw_dev,outer)),color:stroke_color},path);}else stroke_shape(arc_points(x,y,r,r,0,360,circle_segments(rd)).slice(0,-1),true);}
    return;}
   case "ellipse":{
    const x=num("x"),y=num("y"),rx=num("rx",undefined,true),ry=num("ry",undefined,true);if(failed||x===undefined||y===undefined||rx===undefined||ry===undefined)return;const c=tp({x,y}),poly=arc_points(x,y,rx,ry,0,360,circle_segments(Math.max(rx,ry)*ls)).slice(0,-1);
    if(fill_color!==undefined){if(axis_aligned(T)){const rdx=T.b===0&&T.c===0?rx*Math.abs(T.a):ry*Math.abs(T.c),rdy=T.b===0&&T.c===0?ry*Math.abs(T.d):rx*Math.abs(T.b);if(inside_all(frame.clips,box_corners(c.x-rdx,c.y-rdy,c.x+rdx,c.y+rdy)))emit({kind:"ellipse",x:snap(c.x),y:snap(c.y),rx:snap(rdx),ry:snap(rdy),color:fill_color},path);else fill_shape(poly);}else fill_shape(poly);}
    stroke_shape(poly,true);return;}
   case "arc":{
    const x=num("x"),y=num("y"),r=num("radius",undefined,true),s=num("start_angle"),e=num("end_angle");if(failed||x===undefined||y===undefined||r===undefined||s===undefined||e===undefined)return;
    const sweep=sweep_of(s,e),c=tp({x,y}),rd=r*ls,start_dev=s+T.rot;
    if(fill_color!==undefined){if(T.sim&&inside_all(frame.clips,box_corners(c.x-rd,c.y-rd,c.x+rd,c.y+rd)))emit({kind:"arc",x:snap(c.x),y:snap(c.y),radius:snap(rd),color:fill_color,start_angle:snap(start_dev),end_angle:snap(start_dev+sweep)},path);else fill_shape([{x,y},...arc_points(x,y,r,r,s,s+sweep,arc_segments(rd,sweep))]);}
    if(stroke_color!==undefined&&sw!==undefined){if(!dash&&T.sim&&inside_all(frame.clips,box_corners(c.x-rd-sw_dev,c.y-rd-sw_dev,c.x+rd+sw_dev,c.y+rd+sw_dev))){const outer=rd+sw_dev/2;emit({kind:"ring",x:snap(c.x),y:snap(c.y),radius:snap(outer),thickness:snap(Math.min(sw_dev,outer)),color:stroke_color,start_angle:snap(start_dev),end_angle:snap(start_dev+sweep)},path);}else stroke_shape(arc_points(x,y,r,r,s,s+sweep,arc_segments(rd,sweep)),false);}
    return;}
   case "ring":{
    const x=num("x"),y=num("y"),r=num("radius",undefined,true),th=num("thickness",undefined,true),s=num("start_angle",0),e=num("end_angle",360);if(failed||x===undefined||y===undefined||r===undefined||th===undefined||s===undefined||e===undefined)return;
    const sweep=sweep_of(s,e),c=tp({x,y}),rd=r*ls,t=Math.min(th,r),n=arc_segments(rd,sweep),outer=arc_points(x,y,r,r,s,s+sweep,n),inner=arc_points(x,y,r-t,r-t,s,s+sweep,n);
    if(fill_color!==undefined){if(T.sim&&inside_all(frame.clips,box_corners(c.x-rd,c.y-rd,c.x+rd,c.y+rd)))emit({kind:"ring",x:snap(c.x),y:snap(c.y),radius:snap(rd),thickness:snap(t*ls),color:fill_color,start_angle:snap(s+T.rot),end_angle:snap(s+T.rot+sweep)},path);else for(let i=0;i<n;i++)fill_shape([outer[i] as Pt,outer[i+1] as Pt,inner[i+1] as Pt,inner[i] as Pt]);}
    if(stroke_color!==undefined){if(sweep>=360){stroke_shape(outer.slice(0,-1),true);if(r-t>0)stroke_shape(inner.slice(0,-1),true);}else stroke_shape([...outer,...inner.reverse()],true);}
    return;}
   case "line":case "polyline":{const pts=point_list(2);if(failed||!pts)return;if(pts.length>max_points){fail("Too many points");return;}stroke_shape(pts,false);return;}
   case "polygon":case "triangle":{const pts=point_list(kind==="triangle"?3:3);if(failed||!pts)return;if(kind==="triangle"&&pts.length!==3){fail("triangle needs exactly 3 points");return;}if(pts.length>max_points){fail("Too many points");return;}fill_shape(pts);stroke_shape(pts,true);return;}
   case "path":{
    const d=text("d");if(failed||d===undefined)return;const flat=flatten_path(d,max_segments,max_points);if(!flat.ok){fail(`Path data: ${flat.message} (offset ${flat.offset})`,flat.code);return;}
    for(const sub of flat.subpaths){if(!charge(sub.points.length,path))return;if(fill_color!==undefined&&sub.points.length>=3)fill_shape(sub.points);stroke_shape(sub.points,sub.closed);}return;}
   case "text":{
    const x=num("x"),y=num("y"),t=text("text");if(failed||x===undefined||y===undefined||t===undefined)return;const p=tp({x,y});if(!frame.clips.every(c=>inside_convex(p,c)))return;
    const role=typeof item.text_role==="string"?item.text_role:undefined,anchor=item.anchor,baseline=item.baseline;
    emit({kind:"text",x:snap(p.x),y:snap(p.y),text:t,color:with_alpha(fill??env.foreground,a),...(role?{text_role:role}:{}),...(anchor==="start"||anchor==="middle"||anchor==="end"?{anchor}:{}),...(baseline==="top"||baseline==="middle"||baseline==="bottom"||baseline==="alphabetic"?{baseline}:{})},path);return;}
   case "image":{
    const x=num("x"),y=num("y"),w=num("width",undefined,true),h=num("height",undefined,true);if(failed||x===undefined||y===undefined||w===undefined||h===undefined||typeof item.asset!=="string")return;
    const box=bounds_of([tp({x,y}),tp({x:x+w,y}),tp({x:x+w,y:y+h}),tp({x,y:y+h})]);for(const clip of frame.clips){const cb=bounds_of(clip);if(box.x1<cb.x0||box.x0>cb.x1||box.y1<cb.y0||box.y0>cb.y1)return;}
    emit({kind:"image",x:snap(box.x0),y:snap(box.y0),width:snap(box.x1)-snap(box.x0),height:snap(box.y1)-snap(box.y0),asset:item.asset},path);return;}
   case "gradient_rect":{
    const x=num("x"),y=num("y"),w=num("width",undefined,true),h=num("height",undefined,true);const from=colour("from"),to=colour("to");if(failed||x===undefined||y===undefined||w===undefined||h===undefined||from===undefined||to===undefined)return;
    const vertical=item.direction==="vertical",c0=tp({x,y}),c1=tp({x:x+w,y:y+h}),f=with_alpha(from,a),t=with_alpha(to,a);
    if(T.b===0&&T.c===0&&T.a>0&&T.d>0&&inside_all(frame.clips,box_corners(c0.x,c0.y,c1.x,c1.y))){emit({kind:"gradient_rect",x:snap(c0.x),y:snap(c0.y),width:snap(c1.x)-snap(c0.x),height:snap(c1.y)-snap(c0.y),from:f,to:t,direction:vertical?"vertical":"horizontal"},path);return;}
    const pf=parse_hex(f),pt=parse_hex(t),K=16;for(let k=0;k<K;k++){const u0=k/K,u1=(k+1)/K,color=pf&&pt?format_hex(mix_rgba(pf,pt,(k+0.5)/K)):f;const quad=vertical?[{x,y:y+h*u0},{x:x+w,y:y+h*u0},{x:x+w,y:y+h*u1},{x,y:y+h*u1}]:[{x:x+w*u0,y},{x:x+w*u1,y},{x:x+w*u1,y:y+h},{x:x+w*u0,y:y+h}];fill_poly(frame,quad.map(tp),color,path);}return;}
  }
 }
 function walk(list:readonly DrawItem[],frame:Frame,locals:Readonly<Record<string,number>>,path:string):void{
  for(let index=0;index<list.length&&!stopped;index++){
   const item=list[index] as unknown as Obj,here=`${path}[${index}]`;if(!charge(1,here))return;
   const guard=item.if;if(guard!==undefined){let truth:boolean|undefined;if(typeof guard==="boolean")truth=guard;else if(typeof guard==="number")truth=guard!==0;else if(typeof guard==="string"&&guard.startsWith("=")){const r=run(guard,locals,here);if(!r.known){unknown=true;diag("unknown_value",`if: ${r.reason.message}`,here);continue;}truth=typeof r.value==="boolean"?r.value:typeof r.value==="number"?r.value!==0:undefined;}if(truth===undefined){diag("invalid_content","if must be a boolean or number",here);continue;}if(!truth)continue;}
   const kind=item.kind as string;
   if(kind==="repeat"){const raw=item.count;let count:number|undefined;if(typeof raw==="number")count=raw;else if(typeof raw==="string"&&raw.startsWith("=")){const r=run(raw,locals,here);if(!r.known){unknown=true;diag("unknown_value",`count: ${r.reason.message}`,here);continue;}count=typeof r.value==="number"?r.value:undefined;}
    if(count===undefined||!Number.isInteger(count)||count<0||count>max_repeat){diag(count!==undefined&&count>max_repeat?"limit_exceeded":"invalid_content","repeat count must be an integer within the repeat budget",here);continue;}
    const variable=typeof item.var==="string"?item.var:"i";for(let i=0;i<count&&!stopped;i++)walk(item.items as DrawItem[],frame,{...locals,[variable]:i,n:count},`${here}.items`);continue;}
   if(kind==="group"){
    if(frame.depth+1>max_depth){diag("limit_exceeded","Group nesting budget exceeded",here);continue;}
    const tr=(item.transform??{}) as Obj;let failed=false;const val=(v:unknown,fallback:number):number=>{if(v===undefined)return fallback;if(typeof v==="number")return v;if(typeof v==="string"&&v.startsWith("=")){const r=run(v,locals,here);if(r.known&&typeof r.value==="number")return r.value;if(!r.known)unknown=true;}failed=true;diag("invalid_content","group transform values must be numbers",here);return fallback;};
    const translate=Array.isArray(tr.translate)?tr.translate as unknown[]:[0,0],scale=Array.isArray(tr.scale)?tr.scale as unknown[]:[tr.scale??1,tr.scale??1];
    const tx=val(translate[0],0),ty=val(translate[1],0),rot=val(tr.rotate,0),sx=val(scale[0],1),sy=val(scale[1],1),gop=item.opacity===undefined?1:val(item.opacity,1);if(failed)continue;
    const T2=compose(frame.T,make_transform(tx,ty,rot,sx,sy));let clips=frame.clips;
    if(item.clip!==undefined){const c=item.clip as Obj;const cx=val(c.x,0),cy=val(c.y,0),cw=val(c.width,0),ch=val(c.height,0);if(failed)continue;clips=[...clips,box_corners(cx,cy,cx+cw,cy+ch).map(p=>apply(T2,p))];}
    walk(item.draw as DrawItem[],{T:T2,clips,alpha:frame.alpha*(gop<0?0:gop>1?1:gop),depth:frame.depth+1},locals,`${here}.draw`);continue;}
   leaf(item,kind,frame,locals,here);
  }
 }
 walk(items,{T:view,clips:[],alpha:1,depth:0},base_locals,"draw");
 return {primitives:out,diagnostics,unknown};
}
function sweep_of(start:number,end:number):number{const d=end-start;if(d>=360||d<=-360)return 360;if(d>=0)return d;return d-360*Math.floor(d/360);}
function rect_outline(x:number,y:number,w:number,h:number,r:number,ls:number):Pt[]{
 if(r<=0)return [{x,y},{x:x+w,y},{x:x+w,y:y+h},{x,y:y+h}];const n=arc_segments(r*ls,90),out:Pt[]=[];
 const corner=(cx:number,cy:number,from:number):void=>{for(const p of arc_points(cx,cy,r,r,from,from+90,n))out.push(p);};
 corner(x+r,y+r,180);corner(x+w-r,y+r,270);corner(x+w-r,y+h-r,0);corner(x+r,y+h-r,90);return out;
}
export {signed_area2};
