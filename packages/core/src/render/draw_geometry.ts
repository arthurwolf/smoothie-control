import {atan2_degrees,cos_degrees,sin_degrees} from "../state/binding_functions.ts";
/**
 * Deterministic 2-D helpers for the draw pipeline (components-v0.1 section 3). Only IEEE add/sub/mul/div/sqrt/floor/ceil
 * and the degree functions of binding_functions.ts are used, so the C++ mirror is bit-identical.
 */
export interface Pt {readonly x:number;readonly y:number}
/** Affine map x' = a*x + c*y + e, y' = b*x + d*y + f. `sim` = rotation + uniform positive scale (then `rot` degrees and `s` apply). */
export interface Affine {readonly a:number;readonly b:number;readonly c:number;readonly d:number;readonly e:number;readonly f:number;readonly sim:boolean;readonly rot:number;readonly s:number}
export const IDENTITY:Affine=Object.freeze({a:1,b:0,c:0,d:1,e:0,f:0,sim:true,rot:0,s:1});
export const apply=(m:Affine,p:Pt):Pt=>({x:m.a*p.x+m.c*p.y+m.e,y:m.b*p.x+m.d*p.y+m.f});
/** child applied first, then parent. */
export function compose(parent:Affine,child:Affine):Affine{return {a:parent.a*child.a+parent.c*child.b,b:parent.b*child.a+parent.d*child.b,c:parent.a*child.c+parent.c*child.d,d:parent.b*child.c+parent.d*child.d,e:parent.a*child.e+parent.c*child.f+parent.e,f:parent.b*child.e+parent.d*child.f+parent.f,sim:parent.sim&&child.sim,rot:parent.rot+child.rot,s:parent.s*child.s};}
/** translate(tx,ty) . rotate(deg) . scale(sx,sy), applied right to left. */
export function make_transform(tx:number,ty:number,rotate_deg:number,sx:number,sy:number):Affine{const co=cos_degrees(rotate_deg),si=sin_degrees(rotate_deg);return {a:co*sx,b:si*sx,c:-si*sy,d:co*sy,e:tx,f:ty,sim:sx===sy&&sx>0,rot:rotate_deg,s:sx};}
/** Factor by which lengths scale (exact for sim, sqrt(|det|) otherwise). */
export const length_scale=(m:Affine):number=>m.sim?m.s:Math.sqrt(Math.abs(m.a*m.d-m.b*m.c));
/** Axis aligned: no skew/rotation except multiples of 90 degrees (a == d == 0 or b == c == 0). */
export const axis_aligned=(m:Affine):boolean=>m.b===0&&m.c===0||m.a===0&&m.d===0;
export const signed_area2=(poly:readonly Pt[]):number=>{let sum=0;for(let i=0;i<poly.length;i++){const p=poly[i] as Pt,q=poly[(i+1)%poly.length] as Pt;sum+=p.x*q.y-q.x*p.y;}return sum;};
export interface Box {readonly x0:number;readonly y0:number;readonly x1:number;readonly y1:number}
export function bounds_of(points:readonly Pt[]):Box{let x0=Infinity,y0=Infinity,x1=-Infinity,y1=-Infinity;for(const p of points){if(p.x<x0)x0=p.x;if(p.x>x1)x1=p.x;if(p.y<y0)y0=p.y;if(p.y>y1)y1=p.y;}return {x0,y0,x1,y1};}
/** Circle/ellipse flattening: multiples of four so the axis vertices are exact. */
export function circle_segments(radius_device:number):number{const r=Math.abs(radius_device);const k=Math.ceil(Math.sqrt(r)*1.5);return 4*(k<3?3:k>24?24:k);}
export function arc_segments(radius_device:number,sweep_deg:number):number{const full=circle_segments(radius_device);const n=Math.ceil(full*Math.abs(sweep_deg)/360);return n<1?1:n;}
/** Points of an arc (degrees, 0 = +x, clockwise on screen) around (cx,cy). Includes both ends. */
export function arc_points(cx:number,cy:number,rx:number,ry:number,start:number,end:number,segments:number):Pt[]{const out:Pt[]=[];for(let i=0;i<=segments;i++){const a=i===segments?end:start+(end-start)*i/segments;out.push({x:cx+rx*cos_degrees(a),y:cy+ry*sin_degrees(a)});}return out;}
const dist=(p:Pt,q:Pt):number=>Math.sqrt((q.x-p.x)*(q.x-p.x)+(q.y-p.y)*(q.y-p.y));
const curve_count=(length:number,low:number):number=>{const n=Math.ceil(length/8);return n<low?low:n>32?32:n;};
export function quadratic_points(p0:Pt,p1:Pt,p2:Pt):Pt[]{const n=curve_count(dist(p0,p1)+dist(p1,p2),4),out:Pt[]=[];for(let i=1;i<=n;i++){const t=i/n,u=1-t;out.push({x:u*u*p0.x+2*u*t*p1.x+t*t*p2.x,y:u*u*p0.y+2*u*t*p1.y+t*t*p2.y});}return out;}
export function cubic_points(p0:Pt,p1:Pt,p2:Pt,p3:Pt):Pt[]{const n=curve_count(dist(p0,p1)+dist(p1,p2)+dist(p2,p3),6),out:Pt[]=[];for(let i=1;i<=n;i++){const t=i/n,u=1-t,w0=u*u*u,w1=3*u*u*t,w2=3*u*t*t,w3=t*t*t;out.push({x:w0*p0.x+w1*p1.x+w2*p2.x+w3*p3.x,y:w0*p0.y+w1*p1.y+w2*p2.y+w3*p3.y});}return out;}
/** SVG elliptical arc (endpoint form, SVG 1.1 F.6.5) flattened to points after `from`. */
export function svg_arc_points(from:Pt,rx0:number,ry0:number,x_rot:number,large:boolean,sweep:boolean,to:Pt):Pt[]{
 let rx=Math.abs(rx0),ry=Math.abs(ry0);if(rx===0||ry===0||from.x===to.x&&from.y===to.y)return [to];
 const co=cos_degrees(x_rot),si=sin_degrees(x_rot),dx=(from.x-to.x)/2,dy=(from.y-to.y)/2,x1=co*dx+si*dy,y1=-si*dx+co*dy;
 const lambda=x1*x1/(rx*rx)+y1*y1/(ry*ry);if(lambda>1){const s=Math.sqrt(lambda);rx*=s;ry*=s;}
 const num=rx*rx*ry*ry-rx*rx*y1*y1-ry*ry*x1*x1,den=rx*rx*y1*y1+ry*ry*x1*x1;let k=den===0?0:Math.sqrt(Math.max(0,num/den));if(large===sweep)k=-k;
 const cxp=k*rx*y1/ry,cyp=-k*ry*x1/rx,cx=co*cxp-si*cyp+(from.x+to.x)/2,cy=si*cxp+co*cyp+(from.y+to.y)/2;
 const a1=atan2_degrees((y1-cyp)/ry,(x1-cxp)/rx);let sweep_deg=atan2_degrees((-y1-cyp)/ry,(-x1-cxp)/rx)-a1;
 if(!sweep&&sweep_deg>0)sweep_deg-=360;else if(sweep&&sweep_deg<0)sweep_deg+=360;
 const n=arc_segments(Math.max(rx,ry),sweep_deg),out:Pt[]=[];
 for(let i=1;i<=n;i++){if(i===n){out.push(to);break;}const a=a1+sweep_deg*i/n,ex=rx*cos_degrees(a),ey=ry*sin_degrees(a);out.push({x:co*ex-si*ey+cx,y:si*ex+co*ey+cy});}
 return out;
}
const cross=(o:Pt,a:Pt,b:Pt):number=>(a.x-o.x)*(b.y-o.y)-(a.y-o.y)*(b.x-o.x);
export const is_convex=(poly:readonly Pt[]):boolean=>{let sign=0;for(let i=0;i<poly.length;i++){const c=cross(poly[i] as Pt,poly[(i+1)%poly.length] as Pt,poly[(i+2)%poly.length] as Pt);if(c!==0){const s=c>0?1:-1;if(sign===0)sign=s;else if(s!==sign)return false;}}return true;};
export type Triangle=readonly [Pt,Pt,Pt];
export interface TriangulateResult {readonly triangles:Triangle[];readonly ok:boolean}
const inside_tri=(p:Pt,a:Pt,b:Pt,c:Pt):boolean=>cross(a,b,p)>=0&&cross(b,c,p)>=0&&cross(c,a,p)>=0;
/** Ear clipping with a convex fast path (fan). `budget` is decremented per tested pair; exhaustion or a degenerate polygon yields ok=false with the triangles found so far. */
export function triangulate(input:readonly Pt[],budget:{left:number}):TriangulateResult{
 const pts:Pt[]=[];for(const p of input){const q=pts[pts.length-1];if(!q||q.x!==p.x||q.y!==p.y)pts.push(p);}
 while(pts.length>1&&(pts[0] as Pt).x===(pts[pts.length-1] as Pt).x&&(pts[0] as Pt).y===(pts[pts.length-1] as Pt).y)pts.pop();
 if(pts.length<3)return {triangles:[],ok:true};
 if(signed_area2(pts)===0)return {triangles:[],ok:true};
 const ccw=signed_area2(pts)>0,poly=ccw?pts.slice():pts.slice().reverse(),tris:Triangle[]=[];
 if(is_convex(poly)){for(let i=1;i<poly.length-1;i++)tris.push([poly[0] as Pt,poly[i] as Pt,poly[i+1] as Pt]);return {triangles:tris,ok:true};}
 const idx=poly.map((_,i)=>i);let guard=0;
 while(idx.length>3){let clipped=false;for(let k=0;k<idx.length;k++){const ia=idx[(k+idx.length-1)%idx.length] as number,ib=idx[k] as number,ic=idx[(k+1)%idx.length] as number;const a=poly[ia] as Pt,b=poly[ib] as Pt,c=poly[ic] as Pt;if(cross(a,b,c)<=0)continue;let ear=true;for(const j of idx){if(j===ia||j===ib||j===ic)continue;if(--budget.left<0)return {triangles:tris,ok:false};const p=poly[j] as Pt;if(inside_tri(p,a,b,c)&&!(p.x===a.x&&p.y===a.y||p.x===b.x&&p.y===b.y||p.x===c.x&&p.y===c.y)){ear=false;break;}}if(ear){tris.push([a,b,c]);idx.splice(k,1);clipped=true;break;}}if(!clipped||++guard>input.length*input.length)return {triangles:tris,ok:false};}
 tris.push([poly[idx[0] as number] as Pt,poly[idx[1] as number] as Pt,poly[idx[2] as number] as Pt]);return {triangles:tris,ok:true};
}
/** Sutherland-Hodgman against a convex counter-clockwise clipper (device space, y down: "left" test uses cross >= 0 after normalizing orientation). */
export function clip_polygon(subject:readonly Pt[],clipper:readonly Pt[]):Pt[]{
 let out:Pt[]=subject.slice();const ccw=signed_area2(clipper)>0,edges=ccw?clipper:clipper.slice().reverse();
 for(let i=0;i<edges.length&&out.length>0;i++){const a=edges[i] as Pt,b=edges[(i+1)%edges.length] as Pt,input=out;out=[];const side=(p:Pt):number=>cross(a,b,p);
  for(let j=0;j<input.length;j++){const p=input[j] as Pt,q=input[(j+1)%input.length] as Pt,sp=side(p),sq=side(q);
   if(sp>=0){out.push(p);if(sq<0)out.push(meet(p,q,sp,sq));}else if(sq>=0)out.push(meet(p,q,sp,sq));}}
 return out;
}
const meet=(p:Pt,q:Pt,sp:number,sq:number):Pt=>{const t=sp/(sp-sq);return {x:p.x+(q.x-p.x)*t,y:p.y+(q.y-p.y)*t};};
/** Clip a segment to a convex clipper (Cyrus-Beck). Returns undefined when fully outside. */
export function clip_segment(p:Pt,q:Pt,clipper:readonly Pt[]):[Pt,Pt]|undefined{
 const ccw=signed_area2(clipper)>0,edges=ccw?clipper:clipper.slice().reverse();let t0=0,t1=1;const dx=q.x-p.x,dy=q.y-p.y;
 for(let i=0;i<edges.length;i++){const a=edges[i] as Pt,b=edges[(i+1)%edges.length] as Pt,ex=b.x-a.x,ey=b.y-a.y;const num=ex*(p.y-a.y)-ey*(p.x-a.x),den=ex*dy-ey*dx;
  if(den===0){if(num<0)return undefined;continue;}const t=-num/den;if(den>0){if(t>t0)t0=t;}else if(t<t1)t1=t;if(t0>t1)return undefined;}
 return [{x:p.x+dx*t0,y:p.y+dy*t0},{x:p.x+dx*t1,y:p.y+dy*t1}];
}
export const inside_convex=(p:Pt,clipper:readonly Pt[]):boolean=>{const ccw=signed_area2(clipper)>0,edges=ccw?clipper:clipper.slice().reverse();for(let i=0;i<edges.length;i++)if(cross(edges[i] as Pt,edges[(i+1)%edges.length] as Pt,p)<0)return false;return true;};
/** Split an open polyline into dash pieces (lengths in device units). `on` > 0, `off` >= 0. */
export function dash_polyline(points:readonly Pt[],on:number,off:number,max_pieces:number):Pt[][]|undefined{
 const pieces:Pt[][]=[];let drawing=true,remaining=on,current:Pt[]=[points[0] as Pt];
 for(let i=1;i<points.length;i++){let p=points[i-1] as Pt;const q=points[i] as Pt;let length=dist(p,q);if(length===0)continue;const ux=(q.x-p.x)/length,uy=(q.y-p.y)/length;
  while(length>remaining){const next:Pt={x:p.x+ux*remaining,y:p.y+uy*remaining};if(drawing){current.push(next);pieces.push(current);if(pieces.length>max_pieces)return undefined;}length-=remaining;p=next;drawing=!drawing;if(drawing)current=[p];remaining=drawing?on:off;}
  remaining-=length;if(drawing)current.push(q);}
 if(drawing&&current.length>1)pieces.push(current);return pieces;
}
