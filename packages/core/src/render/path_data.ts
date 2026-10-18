import {cubic_points,quadratic_points,svg_arc_points,type Pt} from "./draw_geometry.ts";
/** SVG path data subset (M L H V C S Q T A Z, absolute and relative) flattened to polylines with bounded work. */
export interface Subpath {readonly points:Pt[];readonly closed:boolean}
export type PathResult={readonly ok:true;readonly subpaths:Subpath[]}|{readonly ok:false;readonly code:string;readonly message:string;readonly offset:number};
const ARGS:Readonly<Record<string,number>>={m:2,l:2,h:1,v:1,c:6,s:4,q:4,t:2,a:7,z:0};
export function flatten_path(d:string,max_segments:number,max_points:number):PathResult{
 let i=0;const n=d.length;const fail=(message:string,code="invalid_content"):PathResult=>({ok:false,code,message,offset:i});
 const skip=():void=>{while(i<n&&/[\s,]/u.test(d[i] as string))i++;};
 const number=():number|undefined=>{skip();const m=/^[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?/u.exec(d.slice(i,i+40));if(!m)return undefined;i+=m[0].length;const v=Number(m[0]);return Number.isFinite(v)&&Math.abs(v)<=16777216?v:undefined;};
 const flag=():boolean|undefined=>{skip();const c=d[i];if(c==="0"||c==="1"){i++;return c==="1";}return undefined;};
 const subpaths:Subpath[]=[];let current:Pt[]|undefined,cx=0,cy=0,sx=0,sy=0,segments=0,points=0,last_cmd="",last_ctrl:Pt|undefined,cmd="";
 const push=(p:Pt):boolean=>{if(++points>max_points)return false;(current as Pt[]).push(p);cx=p.x;cy=p.y;return true;};
 const start=(x:number,y:number):boolean=>{if(current&&current.length>0)subpaths.push({points:current,closed:false});current=[];sx=x;sy=y;return push({x,y});};
 while(true){
  skip();if(i>=n)break;const c=d[i] as string;
  if(/[a-zA-Z]/u.test(c)){if(!Object.hasOwn(ARGS,c.toLowerCase()))return fail(`Unsupported path command ${c}`);cmd=c;i++;}
  else if(cmd===""||cmd==="z"||cmd==="Z")return fail("Path data must begin with a command and numbers cannot follow Z");
  if(cmd==="")return fail("Path data must begin with M");
  const lower=cmd.toLowerCase(),rel=cmd!==cmd.toUpperCase();
  if(segments===0&&lower!=="m")return fail("Path data must begin with M");
  if(++segments>max_segments)return fail("Path segment budget exceeded","limit_exceeded");
  if(lower==="z"){if(!current)return fail("Z without subpath");subpaths.push({points:current,closed:true});current=undefined;cx=sx;cy=sy;last_cmd="z";last_ctrl=undefined;continue;}
  const a:number[]=[];const count=ARGS[lower] as number;
  for(let k=0;k<count;k++){if(lower==="a"&&(k===3||k===4)){const f=flag();if(f===undefined)return fail("Arc flag must be 0 or 1");a.push(f?1:0);continue;}const v=number();if(v===undefined)return fail(`Expected number for ${cmd}`);a.push(v);}
  const ox=rel?cx:0,oy=rel?cy:0;
  if(!current&&lower!=="m"){current=[];sx=cx;sy=cy;if(!push({x:cx,y:cy}))return fail("Flattened point budget exceeded","limit_exceeded");}
  let ok=true,ctrl:Pt|undefined;
  switch(lower){
   case "m":ok=start(ox+(a[0] as number),oy+(a[1] as number));cmd=rel?"l":"L";break;
   case "l":ok=push({x:ox+(a[0] as number),y:oy+(a[1] as number)});break;
   case "h":ok=push({x:rel?cx+(a[0] as number):(a[0] as number),y:cy});break;
   case "v":ok=push({x:cx,y:rel?cy+(a[0] as number):(a[0] as number)});break;
   case "c":{const p1={x:ox+(a[0] as number),y:oy+(a[1] as number)},p2={x:ox+(a[2] as number),y:oy+(a[3] as number)},p3={x:ox+(a[4] as number),y:oy+(a[5] as number)};for(const p of cubic_points({x:cx,y:cy},p1,p2,p3)){if(!push(p)){ok=false;break;}}ctrl=p2;break;}
   case "s":{const r=/[cs]/u.test(last_cmd)&&last_ctrl?{x:2*cx-last_ctrl.x,y:2*cy-last_ctrl.y}:{x:cx,y:cy};const p2={x:ox+(a[0] as number),y:oy+(a[1] as number)},p3={x:ox+(a[2] as number),y:oy+(a[3] as number)};for(const p of cubic_points({x:cx,y:cy},r,p2,p3)){if(!push(p)){ok=false;break;}}ctrl=p2;break;}
   case "q":{const p1={x:ox+(a[0] as number),y:oy+(a[1] as number)},p2={x:ox+(a[2] as number),y:oy+(a[3] as number)};for(const p of quadratic_points({x:cx,y:cy},p1,p2)){if(!push(p)){ok=false;break;}}ctrl=p1;break;}
   case "t":{const r=/[qt]/u.test(last_cmd)&&last_ctrl?{x:2*cx-last_ctrl.x,y:2*cy-last_ctrl.y}:{x:cx,y:cy};const p2={x:ox+(a[0] as number),y:oy+(a[1] as number)};for(const p of quadratic_points({x:cx,y:cy},r,p2)){if(!push(p)){ok=false;break;}}ctrl=r;break;}
   case "a":{for(const p of svg_arc_points({x:cx,y:cy},a[0] as number,a[1] as number,a[2] as number,a[3]===1,a[4]===1,{x:ox+(a[5] as number),y:oy+(a[6] as number)})){if(!push(p)){ok=false;break;}}break;}
  }
  if(!ok)return fail("Flattened point budget exceeded","limit_exceeded");
  last_cmd=lower;last_ctrl=ctrl;
 }
 if(current&&current.length>0)subpaths.push({points:current,closed:false});
 if(subpaths.length===0)return fail("Path has no segments");
 return {ok:true,subpaths};
}
