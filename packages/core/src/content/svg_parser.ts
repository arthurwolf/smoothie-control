import {DEFAULT_LIMITS,type DrawItem,type FitMode,type Limits} from "@smoothie-control/contracts";
import {atan2_degrees} from "../state/binding_functions.ts";
/**
 * Bounded parser for the SVG subset of components-v0.1 section 3.1. Hand written, no DOM, no regular-expression backtracking
 * on untrusted input larger than one token. Output is an authored draw list in viewBox space plus view_box and fit, so the
 * runtime only ever evaluates the draw vocabulary (spec: "no new renderer code").
 */
export interface SvgParsed {readonly items:readonly DrawItem[];readonly view_box:readonly [number,number,number,number];readonly fit:FitMode}
export interface SvgFailure {readonly code:string;readonly message:string;readonly line:number;readonly column:number}
export type SvgResult={readonly ok:true;readonly value:SvgParsed}|{readonly ok:false;readonly error:SvgFailure};
interface Element {name:string;attrs:Map<string,string>;children:Element[];text:string;offset:number}
class Reject extends Error{constructor(readonly code:string,message:string,readonly offset:number){super(message);}}
const NAME=/^[A-Za-z_][A-Za-z0-9_.:-]*$/u;
const MAX_XML_DEPTH=32;
const REJECTED=new Map<string,string>([["image","images are not supported"],["use","use/external references are not supported"],["defs","defs are not supported"],["style","CSS is not supported"],["script","scripts are not supported"],["foreignObject","foreignObject is not supported"],["mask","masks are not supported"],["clipPath","clipPath is not supported (use a group clip in a canvas)"],["linearGradient","gradients are not supported (use gradient_rect)"],["radialGradient","gradients are not supported (use gradient_rect)"],["pattern","patterns are not supported"],["symbol","symbols are not supported"],["marker","markers are not supported"],["filter","filters are not supported"],["tspan","tspan is not supported"],["a","links are not supported"],["switch","switch is not supported"],["animate","animation is not supported"],["set","animation is not supported"],["animateTransform","animation is not supported"]]);
const IGNORED_ATTRIBUTES=new Set(["id","class","xmlns","version","xml:space","stroke-miterlimit","clip-rule","role","focusable","data-name"]);
function entities(text:string,offset:number):string{
 if(!text.includes("&"))return text;
 return text.replace(/&(#x[0-9A-Fa-f]{1,6}|#[0-9]{1,7}|[A-Za-z]+);/gu,(whole,name:string)=>{
  if(name==="amp")return "&";if(name==="lt")return "<";if(name==="gt")return ">";if(name==="quot")return "\"";if(name==="apos")return "'";
  if(name.startsWith("#")){const code=name[1]==="x"?parseInt(name.slice(2),16):parseInt(name.slice(1),10);if(code>0&&code<=0x10ffff&&!(code>=0xd800&&code<=0xdfff)&&code!==0xfffe&&code!==0xffff)return String.fromCodePoint(code);}
  throw new Reject("invalid_content",`Unsupported entity ${whole}`,offset);
 }).replace(/&(?![A-Za-z#])/gu,()=>{throw new Reject("invalid_content","Stray ampersand",offset);});
}
function tokenize(markup:string,max_elements:number):Element{
 let i=0;const n=markup.length;let root:Element|undefined;const stack:Element[]=[];let count=0;
 const fail=(message:string,at=i):never=>{throw new Reject("invalid_content",message,at);};
 const skip_space=():void=>{while(i<n&&/[\t\n\r ]/u.test(markup[i] as string))i++;};
 if(markup.charCodeAt(0)===0xfeff)i=1;
 while(i<n){
  if(markup[i]!=="<"){
   const end=markup.indexOf("<",i);const stop=end<0?n:end;const raw=markup.slice(i,stop);
   const top=stack[stack.length-1];
   if(raw.trim()!==""){if(!top)return fail("Text outside the root element");if(top.name!=="text"&&top.name!=="title"&&top.name!=="desc")fail(`Text is only allowed inside <text> (found in <${top.name}>)`);(top as Element).text+=entities(raw,i);}
   else if(top&&top.name==="text")top.text+=" ";
   i=stop;continue;
  }
  if(markup.startsWith("<!--",i)){const end=markup.indexOf("-->",i+4);if(end<0)fail("Unterminated comment");i=end+3;continue;}
  if(markup.startsWith("<?",i)){if(stack.length||root)fail("Processing instructions are only allowed before the root element");const end=markup.indexOf("?>",i+2);if(end<0)fail("Unterminated processing instruction");i=end+2;continue;}
  if(markup.startsWith("<![CDATA[",i))fail("CDATA is not supported");
  if(markup.startsWith("<!",i))fail("DOCTYPE and entity declarations are not supported");
  if(markup.startsWith("</",i)){
   const end=markup.indexOf(">",i);if(end<0)fail("Unterminated end tag");const name=markup.slice(i+2,end).trim();const top=stack.pop();
   if(!top||top.name!==name)fail(`Mismatched end tag </${name}>`);i=end+1;continue;
  }
  const start=i;i++;const ns=i;while(i<n&&/[A-Za-z0-9_.:-]/u.test(markup[i] as string))i++;const name=markup.slice(ns,i);
  if(!NAME.test(name))fail("Invalid element name",start);
  if(name.includes(":"))fail(`Namespaced element <${name}> is not supported`,start);
  if(++count>max_elements)throw new Reject("limit_exceeded","Too many elements",start);
  const element:Element={name,attrs:new Map(),children:[],text:"",offset:start};
  for(;;){
   skip_space();if(i>=n)fail("Unterminated start tag",start);
   if(markup[i]===">"){i++;break;}
   if(markup[i]==="/"&&markup[i+1]===">"){i+=2;element.attrs.set("\u0000selfclosed","1");break;}
   const as=i;while(i<n&&/[A-Za-z0-9_.:-]/u.test(markup[i] as string))i++;const attr=markup.slice(as,i);if(!attr||!NAME.test(attr))fail("Invalid attribute name",as);
   skip_space();if(markup[i]!=="=")fail(`Attribute ${attr} needs a value`,as);i++;skip_space();
   const quote=markup[i] as string;if(quote!=="\""&&quote!=="'")fail(`Attribute ${attr} value must be quoted`,i);const vend=markup.indexOf(quote,i+1);if(vend<0)fail("Unterminated attribute value",i);
   const value=markup.slice(i+1,vend);if(value.includes("<"))fail("'<' is not allowed in attribute values",i);
   if(element.attrs.has(attr))fail(`Duplicate attribute ${attr}`,as);element.attrs.set(attr,entities(value,i));i=vend+1;
  }
  const self_closed=element.attrs.delete("\u0000selfclosed");
  const parent=stack[stack.length-1];if(parent)parent.children.push(element);else{if(root)fail("Only one root element is allowed",start);root=element;}
  if(!self_closed){if(stack.length+1>MAX_XML_DEPTH)throw new Reject("limit_exceeded","Element nesting is too deep",start);stack.push(element);}
 }
 if(stack.length)fail("Unclosed element <"+(stack[stack.length-1] as Element).name+">");
 if(!root)fail("No root element");
 return root as Element;
}
interface Style {fill:string;stroke:string;stroke_width:number;fill_opacity:number;stroke_opacity:number;cap:string;join:string;dash?:readonly [number,number];role?:string;anchor?:string}
const DEFAULT_STYLE:Style={fill:"current",stroke:"none",stroke_width:1,fill_opacity:1,stroke_opacity:1,cap:"butt",join:"miter"};
function number(text:string|undefined,element:Element,what:string,fallback?:number):number{
 if(text===undefined){if(fallback===undefined)throw new Reject("invalid_content",`<${element.name}> needs ${what}`,element.offset);return fallback;}
 const m=/^\s*([+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)(px)?\s*$/u.exec(text);
 if(!m)throw new Reject("invalid_content",`<${element.name}> ${what} must be a plain number (units other than px are not supported): ${text.slice(0,24)}`,element.offset);
 const value=Number(m[1]);if(!Number.isFinite(value)||Math.abs(value)>16777216)throw new Reject("invalid_content",`<${element.name}> ${what} is out of range`,element.offset);return value;
}
function numbers(text:string,element:Element,what:string,limit:number):number[]{
 const out:number[]=[];const parts=text.trim().split(/[\s,]+/u).filter(Boolean);if(parts.length>limit)throw new Reject("limit_exceeded",`<${element.name}> ${what} has too many values`,element.offset);
 for(const part of parts)out.push(number(part,element,what));return out;
}
function color(text:string,element:Element,what:string):string{
 const t=text.trim();
 if(t==="none")return "none";if(t==="currentColor")return "current";
 if(t.startsWith("token:")){const name=t.slice(6);if(!/^[a-z][a-z0-9_]*$/u.test(name))throw new Reject("invalid_content",`<${element.name}> ${what} has an invalid theme token`,element.offset);return name;}
 const m=/^#([0-9A-Fa-f]{3}|[0-9A-Fa-f]{6}|[0-9A-Fa-f]{8})$/u.exec(t);
 if(m){const h=(m[1] as string).toLowerCase();return h.length===3?`#${h[0]}${h[0]}${h[1]}${h[1]}${h[2]}${h[2]}`:`#${h}`;}
 throw new Reject("invalid_content",`<${element.name}> ${what} "${t.slice(0,24)}" is not supported (use #rgb, #rrggbb, none, currentColor or token:name)`,element.offset);
}
function unit_interval(text:string|undefined,element:Element,what:string):number|undefined{if(text===undefined)return undefined;const v=number(text,element,what);if(v<0||v>1)throw new Reject("invalid_content",`<${element.name}> ${what} must be between 0 and 1`,element.offset);return v;}
function inherit(parent:Style,e:Element):Style{
 const s:{-readonly [K in keyof Style]:Style[K]}={...parent};const a=e.attrs;
 if(a.has("fill"))s.fill=color(a.get("fill") as string,e,"fill");
 if(a.has("stroke"))s.stroke=color(a.get("stroke") as string,e,"stroke");
 if(a.has("stroke-width")){const w=number(a.get("stroke-width"),e,"stroke-width");if(w<0)throw new Reject("invalid_content",`<${e.name}> stroke-width must not be negative`,e.offset);s.stroke_width=w;}
 const fo=unit_interval(a.get("fill-opacity"),e,"fill-opacity");if(fo!==undefined)s.fill_opacity=fo;
 const so=unit_interval(a.get("stroke-opacity"),e,"stroke-opacity");if(so!==undefined)s.stroke_opacity=so;
 if(a.has("stroke-linecap")){const v=a.get("stroke-linecap") as string;if(!["butt","round","square"].includes(v))throw new Reject("invalid_content",`<${e.name}> stroke-linecap ${v} is not supported`,e.offset);s.cap=v;}
 if(a.has("stroke-linejoin")){const v=a.get("stroke-linejoin") as string;if(!["miter","round","bevel"].includes(v))throw new Reject("invalid_content",`<${e.name}> stroke-linejoin ${v} is not supported`,e.offset);s.join=v;}
 if(a.has("stroke-dasharray")){const v=(a.get("stroke-dasharray") as string).trim();if(v==="none")delete s.dash;else{const d=numbers(v,e,"stroke-dasharray",4);if(d.length===1)s.dash=[d[0] as number,d[0] as number];else if(d.length===2)s.dash=[d[0] as number,d[1] as number];else throw new Reject("invalid_content",`<${e.name}> stroke-dasharray supports one or two values`,e.offset);if((s.dash[0])<=0||s.dash[1]<0)delete s.dash;}}
 if(a.has("text-anchor")){const v=a.get("text-anchor") as string;if(!["start","middle","end"].includes(v))throw new Reject("invalid_content",`<${e.name}> text-anchor ${v} is not supported`,e.offset);s.anchor=v;}
 if(a.has("data-role"))s.role=a.get("data-role") as string;
 if(a.has("fill-rule")&&a.get("fill-rule")!=="nonzero")throw new Reject("invalid_content",`<${e.name}> fill-rule evenodd is not supported`,e.offset);
 return s;
}
const SHAPE_ATTRIBUTES:Readonly<Record<string,readonly string[]>>={
 rect:["x","y","width","height","rx","ry"],circle:["cx","cy","r"],ellipse:["cx","cy","rx","ry"],line:["x1","y1","x2","y2"],polyline:["points"],polygon:["points"],path:["d"],text:["x","y"],g:[],svg:["viewBox","width","height","preserveAspectRatio"],title:[],desc:[],
};
const STYLE_ATTRIBUTES=["fill","stroke","stroke-width","fill-opacity","stroke-opacity","stroke-linecap","stroke-linejoin","stroke-dasharray","opacity","transform","text-anchor","data-role","fill-rule"];
function check_attributes(e:Element):void{
 const allowed=SHAPE_ATTRIBUTES[e.name]??[];
 for(const key of e.attrs.keys()){
  if(allowed.includes(key)||STYLE_ATTRIBUTES.includes(key)||IGNORED_ATTRIBUTES.has(key)||key.startsWith("aria-"))continue;
  if(key==="style")throw new Reject("invalid_content","The style attribute (CSS) is not supported; use presentation attributes",e.offset);
  if(key.startsWith("xlink:")||key==="href"||key.startsWith("xmlns:"))throw new Reject("invalid_content",`External reference attribute ${key} is not supported`,e.offset);
  throw new Reject("invalid_content",`Attribute ${key} on <${e.name}> is not supported`,e.offset);
 }
}
interface Stage {translate?:readonly [number,number];rotate?:number;scale?:readonly [number,number]|number}
/** Transform list to nested groups; consecutive functions in translate, rotate, scale order share one group. */
function transform_stages(text:string,e:Element):Stage[]{
 const stages:Stage[]=[];let current:Stage={};let last=-1;
 const flush=():void=>{if(Object.keys(current).length){stages.push(current);}current={};last=-1;};
 const put=(order:number,patch:Stage):void=>{if(order<=last)flush();current={...current,...patch};last=order;};
 const re=/\s*(translate|scale|rotate|matrix)\s*\(([^()]*)\)\s*,?/gy;let position=0;
 while(position<text.length){
  re.lastIndex=position;const m=re.exec(text);if(!m){if(text.slice(position).trim()==="")break;throw new Reject("invalid_content",`<${e.name}> transform "${text.slice(0,32)}" is not supported (translate, scale, rotate, matrix only)`,e.offset);}
  position=re.lastIndex;const v=numbers(m[2] as string,e,"transform",6),fn=m[1] as string;
  if(fn==="translate"){if(v.length<1||v.length>2)throw new Reject("invalid_content",`<${e.name}> translate needs 1 or 2 numbers`,e.offset);put(0,{translate:[v[0] as number,v[1] ?? 0]});}
  else if(fn==="scale"){if(v.length<1||v.length>2)throw new Reject("invalid_content",`<${e.name}> scale needs 1 or 2 numbers`,e.offset);put(2,{scale:[v[0] as number,v[1] ?? (v[0] as number)]});}
  else if(fn==="rotate"){
   if(v.length===1)put(1,{rotate:v[0] as number});
   else if(v.length===3){const [a,cx,cy]=v as [number,number,number];put(0,{translate:[cx,cy]});put(1,{rotate:a});flush();put(0,{translate:[-cx,-cy]});}
   else throw new Reject("invalid_content",`<${e.name}> rotate needs 1 or 3 numbers`,e.offset);
  }else{
   if(v.length!==6)throw new Reject("invalid_content",`<${e.name}> matrix needs 6 numbers`,e.offset);
   const [a,b,c,d,tx,ty]=v as [number,number,number,number,number,number];const sx=Math.sqrt(a*a+b*b),det=a*d-b*c;
   if(sx===0||Math.abs(a*c+b*d)>1e-6*(sx*sx)||det<=0)throw new Reject("invalid_content",`<${e.name}> matrix with skew, reflection or zero scale is not supported`,e.offset);
   const sy=det/sx,rot=atan2_degrees(b,a);const patch:Stage={translate:[tx,ty]};put(0,patch);if(rot!==0)put(1,{rotate:rot});if(sx!==1||sy!==1)put(2,{scale:[sx,sy]});
  }
 }
 flush();return stages;
}
const clean_number=(v:number):number=>Math.round(v*1e9)/1e9;
function wrap(items:DrawItem[],transform:string|undefined,opacity:number,e:Element):DrawItem[]{
 let out=items;
 if(opacity<1&&out.length)out=[{kind:"group",opacity,draw:out} as DrawItem];
 if(transform!==undefined){const stages=transform_stages(transform,e);for(let k=stages.length-1;k>=0;k--){const st=stages[k] as Stage;out=[{kind:"group",transform:{...(st.translate?{translate:[clean_number(st.translate[0]),clean_number(st.translate[1])]}:{}),...(st.rotate!==undefined?{rotate:clean_number(st.rotate)}:{}),...(st.scale?{scale:st.scale}:{})},draw:out} as DrawItem];}}
 return out;
}
function paint(e:Element,s:Style,geometry:Record<string,unknown>,kind:string,fillable:boolean,stroke_only=false):DrawItem[]{
 const out:DrawItem[]=[];const fill_visible=fillable&&!stroke_only&&s.fill!=="none"&&s.fill_opacity>0,stroke_visible=s.stroke!=="none"&&s.stroke_width>0&&s.stroke_opacity>0;
 const stroke_fields={stroke:s.stroke,stroke_width:s.stroke_width,...(s.dash?{dash:[...s.dash]}:{}),...(s.cap!=="butt"?{cap:s.cap}:{}),...(s.join!=="miter"?{join:s.join}:{})};
 if(stroke_only){if(stroke_visible)out.push({kind,...geometry,...stroke_fields,...(s.stroke_opacity<1?{opacity:s.stroke_opacity}:{})} as unknown as DrawItem);return out;}
 if(fill_visible&&stroke_visible&&s.fill_opacity!==s.stroke_opacity){out.push({kind,...geometry,fill:s.fill,stroke:"none",...(s.fill_opacity<1?{opacity:s.fill_opacity}:{})} as unknown as DrawItem);out.push({kind,...geometry,fill:"none",...stroke_fields,...(s.stroke_opacity<1?{opacity:s.stroke_opacity}:{})} as unknown as DrawItem);return out;}
 if(fill_visible||stroke_visible){const opacity=fill_visible?s.fill_opacity:s.stroke_opacity;out.push({kind,...geometry,fill:fill_visible?s.fill:"none",...(stroke_visible?stroke_fields:{stroke:"none"}),...(opacity<1?{opacity}:{})} as unknown as DrawItem);}
 return out;
}
function points(e:Element,min:number,limit:number):{x:number;y:number}[]{
 const v=numbers(e.attrs.get("points") ?? "",e,"points",limit*2);if(v.length%2!==0||v.length/2<min)throw new Reject("invalid_content",`<${e.name}> points needs at least ${min} coordinate pairs`,e.offset);
 const out:{x:number;y:number}[]=[];for(let k=0;k<v.length;k+=2)out.push({x:v[k] as number,y:v[k+1] as number});return out;
}
function convert(e:Element,parent:Style,limit:number):DrawItem[]{
 check_attributes(e);const reason=REJECTED.get(e.name);if(reason)throw new Reject("invalid_content",`<${e.name}> ${reason}`,e.offset);
 if(!Object.hasOwn(SHAPE_ATTRIBUTES,e.name))throw new Reject("invalid_content",`Element <${e.name}> is not supported`,e.offset);
 if(e.name==="title"||e.name==="desc")return [];
 const s=inherit(parent,e);const a=e.attrs;const opacity=unit_interval(a.get("opacity"),e,"opacity")??1;let items:DrawItem[]=[];
 const num=(key:string,fallback?:number):number=>number(a.get(key),e,key,fallback);
 switch(e.name){
  case "g":for(const child of e.children)items.push(...convert(child,s,limit));break;
  case "svg":throw new Reject("invalid_content","Nested <svg> is not supported",e.offset);
  case "rect":{const w=num("width"),h=num("height");if(w<0||h<0)throw new Reject("invalid_content","<rect> width and height must not be negative",e.offset);const rx=a.has("rx")?num("rx"):a.has("ry")?num("ry"):0,ry=a.has("ry")?num("ry"):rx;const radius=Math.min(rx,ry);items=paint(e,s,{x:num("x",0),y:num("y",0),width:w,height:h,...(radius>0?{radius}:{})},radius>0?"rounded_rect":"rect",true);break;}
  case "circle":{const r=num("r");if(r<0)throw new Reject("invalid_content","<circle> r must not be negative",e.offset);items=paint(e,s,{x:num("cx",0),y:num("cy",0),radius:r},"circle",true);break;}
  case "ellipse":{const rx=num("rx"),ry=num("ry");if(rx<0||ry<0)throw new Reject("invalid_content","<ellipse> radii must not be negative",e.offset);items=paint(e,s,{x:num("cx",0),y:num("cy",0),rx,ry},"ellipse",true);break;}
  case "line":items=paint(e,s,{points:[{x:num("x1",0),y:num("y1",0)},{x:num("x2",0),y:num("y2",0)}]},"line",false,true);break;
  case "polyline":{const pts=points(e,2,limit);if(s.fill!=="none"&&s.fill_opacity>0&&pts.length>=3)items.push(...paint(e,s,{points:pts},"polygon",true).map(i=>({...i,stroke:"none"} as unknown as DrawItem)).filter(i=>(i as {fill?:string}).fill!=="none"));items.push(...paint(e,s,{points:pts},"polyline",false,true));break;}
  case "polygon":items=paint(e,s,{points:points(e,3,limit)},"polygon",true);break;
  case "path":{const d=a.get("d");if(d===undefined||d.trim()==="")throw new Reject("invalid_content","<path> needs d",e.offset);items=paint(e,s,{d},"path",true);break;}
  case "text":{
   if(e.children.length)throw new Reject("invalid_content","<text> children (tspan) are not supported",e.offset);const content=e.text.replace(/\s+/gu," ").trim();if(!content)return [];
   if(content.startsWith("="))throw new Reject("invalid_content","<text> content must not start with \"=\" (reserved for expressions)",e.offset);
   if(s.fill!=="none"&&s.fill_opacity>0)items=[{kind:"text",x:num("x",0),y:num("y",0),text:content,fill:s.fill,anchor:s.anchor ?? "start",baseline:"alphabetic",...(s.role?{text_role:s.role}:{}),...(s.fill_opacity<1?{opacity:s.fill_opacity}:{})} as unknown as DrawItem];break;}
 }
 return wrap(items,a.get("transform"),opacity,e);
}
/** Convert SVG markup. `max_bytes` and element counts come from Limits. */
export function parse_svg(markup:string,limits:Limits):SvgResult{
 const locate=(offset:number):{line:number;column:number}=>{let line=1,column=1;for(let k=0;k<offset&&k<markup.length;k++){if(markup[k]==="\n"){line++;column=1;}else column++;}return {line,column};};
 const failure=(error:Reject):SvgResult=>({ok:false,error:{code:error.code,message:error.message,...locate(error.offset)}});
 const max_bytes=limits.max_svg_bytes??DEFAULT_LIMITS.max_svg_bytes;
 if(markup.length>max_bytes||new TextEncoder().encode(markup).length>max_bytes)return {ok:false,error:{code:"limit_exceeded",message:`SVG markup exceeds ${max_bytes} bytes`,line:1,column:1}};
 try{
  const root=tokenize(markup,limits.max_draw_primitives);
  if(root.name!=="svg")throw new Reject("invalid_content",`Root element must be <svg>, found <${root.name}>`,root.offset);
  check_attributes(root);
  let view_box:[number,number,number,number];
  const vb=root.attrs.get("viewBox");
  if(vb!==undefined){const v=numbers(vb,root,"viewBox",4);if(v.length!==4||(v[2] as number)<=0||(v[3] as number)<=0)throw new Reject("invalid_content","viewBox needs 4 numbers with positive width and height",root.offset);view_box=v as [number,number,number,number];}
  else{const w=number(root.attrs.get("width"),root,"width"),h=number(root.attrs.get("height"),root,"height");if(w<=0||h<=0)throw new Reject("invalid_content","svg width and height must be positive",root.offset);view_box=[0,0,w,h];}
  const par=root.attrs.get("preserveAspectRatio");let fit:FitMode="meet";
  if(par!==undefined){const p=par.trim();if(p==="none")fit="stretch";else if(/^x(Min|Mid|Max)Y(Min|Mid|Max)(\s+(meet|slice))?$/u.test(p)){if(!p.startsWith("xMidYMid"))throw new Reject("invalid_content","Only xMidYMid alignment is supported",root.offset);fit=p.endsWith("slice")?"slice":"meet";}else throw new Reject("invalid_content","Unsupported preserveAspectRatio",root.offset);}
  const style=inherit(DEFAULT_STYLE,root);const items:DrawItem[]=[];
  if(root.text.trim())throw new Reject("invalid_content","Text is only allowed inside <text>",root.offset);
  for(const child of root.children)items.push(...convert(child,style,limits.max_sequence_items));
  const wrapped=wrap(items,root.attrs.get("transform"),unit_interval(root.attrs.get("opacity"),root,"opacity")??1,root);
  return {ok:true,value:{items:wrapped,view_box,fit}};
 }catch(error){if(error instanceof Reject)return failure(error);throw error;}
}
