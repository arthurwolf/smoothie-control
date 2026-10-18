import type {JsonValue,Limits,ThemeTokens} from "@smoothie-control/contracts";
import {format_number,scalar_text} from "./number_format.ts";
import {utf8_size} from "../content/limits.ts";
/**
 * Closed function table of the expression language (contracts/spec/components-v0.1.md section 2).
 * Everything here uses only IEEE-754 add/sub/mul/div/sqrt/floor and fixed constants so the C++ mirror is bit-identical
 * (build it with floating-point contraction disabled). No libm transcendental function is ever called.
 */
export interface FunctionSpec {readonly min:number;readonly max:number;readonly color:boolean}
export const FUNCTIONS:Readonly<Record<string,FunctionSpec>>=Object.freeze({
 min:{min:2,max:8,color:false},max:{min:2,max:8,color:false},clamp:{min:3,max:3,color:false},abs:{min:1,max:1,color:false},floor:{min:1,max:1,color:false},ceil:{min:1,max:1,color:false},round:{min:1,max:1,color:false},trunc:{min:1,max:1,color:false},
 sqrt:{min:1,max:1,color:false},pow:{min:2,max:2,color:false},sin:{min:1,max:1,color:false},cos:{min:1,max:1,color:false},tan:{min:1,max:1,color:false},atan2:{min:2,max:2,color:false},pi:{min:0,max:0,color:false},
 mix:{min:3,max:3,color:false},map:{min:5,max:5,color:false},sign:{min:1,max:1,color:false},mod:{min:2,max:2,color:false},len:{min:1,max:1,color:false},at:{min:2,max:2,color:false},fmt:{min:1,max:2,color:false},concat:{min:1,max:16,color:false},
 sum:{min:1,max:2,color:false},min_of:{min:1,max:2,color:false},max_of:{min:1,max:2,color:false},avg:{min:1,max:2,color:false},join:{min:1,max:2,color:false},substr:{min:2,max:3,color:false},split:{min:2,max:2,color:false},contains:{min:2,max:2,color:false},lower:{min:1,max:1,color:false},upper:{min:1,max:1,color:false},
 color:{min:1,max:1,color:true},alpha:{min:2,max:2,color:true},mix_color:{min:3,max:3,color:true},ramp:{min:2,max:2,color:true},token:{min:1,max:1,color:true},lerp_angle:{min:3,max:3,color:false},
});
export type FunctionOutcome={readonly ok:true;readonly value:JsonValue}|{readonly ok:false;readonly code:string;readonly message:string};
const ok=(value:JsonValue):FunctionOutcome=>({ok:true,value});
const bad=(message:string,code="unknown_value"):FunctionOutcome=>({ok:false,code,message});
const arithmetic=(message:string):FunctionOutcome=>bad(message,"arithmetic_error");
/** Numeric results follow the arithmetic rule: finite, integers safe; negative zero becomes zero. */
export function checked_number(n:number):FunctionOutcome{if(!Number.isFinite(n)||Number.isInteger(n)&&!Number.isSafeInteger(n))return arithmetic("Arithmetic overflow");return ok(n===0?0:n);}
export const PI=3.141592653589793;
const DEG_TO_RAD=0.017453292519943295,RAD_TO_DEG=57.29577951308232;
/** Fixed-degree Taylor series; |t| <= 45 degrees. */
function sin_small(t:number):number{const x=t*DEG_TO_RAD,x2=x*x;return x*(1+x2*(-1/6+x2*(1/120+x2*(-1/5040+x2*(1/362880+x2*(-1/39916800+x2*(1/6227020800+x2*(-1/1307674368000))))))));}
function cos_small(t:number):number{const x=t*DEG_TO_RAD,x2=x*x;return 1+x2*(-1/2+x2*(1/24+x2*(-1/720+x2*(1/40320+x2*(-1/3628800+x2*(1/479001600+x2*(-1/87178291200)))))));}
/** Degrees reduced to [0,360) using floor division only. */
function reduce_degrees(d:number):number{let r=d-360*Math.floor(d/360);if(r<0)r+=360;if(r>=360)r-=360;return r;}
export function sin_degrees(d:number):number{const r=reduce_degrees(d),q=Math.floor((r+45)/90),t=r-90*q;switch(q%4){case 0:return sin_small(t);case 1:return cos_small(t);case 2:return -sin_small(t);default:return -cos_small(t);}}
export function cos_degrees(d:number):number{const r=reduce_degrees(d),q=Math.floor((r+45)/90),t=r-90*q;switch(q%4){case 0:return cos_small(t);case 1:return -sin_small(t);case 2:return -cos_small(t);default:return sin_small(t);}}
/** atan of u in [0, tan(22.5deg)] by a 24-term series (radians). */
function atan_series(u:number):number{const u2=u*u;let sum=0;for(let k=23;k>=0;k--)sum=(k%2===0?1:-1)/(2*k+1)+u2*sum;return u*sum;}
/** atan(t) for t in [0,1], radians, via one half-angle reduction. */
function atan_unit(t:number):number{if(t<=0.41421356237309503)return atan_series(t);return PI/4-atan_series((1-t)/(1+t));}
export function atan2_degrees(y:number,x:number):number{if(x===0&&y===0)return 0;const a=Math.abs(y),b=Math.abs(x);let deg=(a<=b?atan_unit(a/b):PI/2-atan_unit(b/a))*RAD_TO_DEG;if(x<0)deg=180-deg;if(y<0)deg=-deg;return deg===0?0:deg;}
/** Integer powers only, exponent in -64..64, by repeated squaring (no libm pow). */
export function pow_integer(base:number,exponent:number):number|undefined{if(!Number.isInteger(exponent)||exponent<-64||exponent>64)return undefined;if(base===0&&exponent<0)return undefined;let n=Math.abs(exponent),result=1,factor=base;while(n>0){if(n%2===1)result*=factor;factor*=factor;n=Math.floor(n/2);}return exponent<0?1/result:result;}
export function floored_mod(a:number,b:number):number{return a-b*Math.floor(a/b);}
const HEX=/^#[0-9a-f]{6}(?:[0-9a-f]{2})?$/u;
/** Parsed color: 8-bit integer channels. */
export interface Rgba {readonly r:number;readonly g:number;readonly b:number;readonly a:number}
export function parse_hex(text:string):Rgba|undefined{const lower=text.toLowerCase();if(!HEX.test(lower))return undefined;const byte=(i:number):number=>parseInt(lower.slice(i,i+2),16);return {r:byte(1),g:byte(3),b:byte(5),a:lower.length===9?byte(7):255};}
const hex2=(n:number):string=>(n<16?"0":"")+n.toString(16);
export function format_hex(c:Rgba):string{return `#${hex2(c.r)}${hex2(c.g)}${hex2(c.b)}${c.a===255?"":hex2(c.a)}`;}
/** Theme token or literal hex to normalized lowercase hex, or undefined. `transparent` is #00000000 unless the theme defines it. */
export function resolve_color_text(text:string,theme:ThemeTokens|undefined,depth=0):string|undefined{const direct=parse_hex(text);if(direct)return format_hex(direct);const token=theme?.colors[text];if(token!==undefined&&depth<4&&Object.hasOwn(theme?.colors??{},text))return resolve_color_text(token,theme,depth+1);if(text==="transparent")return "#00000000";return undefined;}
const channel=(a:number,b:number,t:number):number=>Math.floor(a+(b-a)*t+0.5);
export function mix_rgba(a:Rgba,b:Rgba,t:number):Rgba{const u=t<0?0:t>1?1:t;return {r:channel(a.r,b.r,u),g:channel(a.g,b.g,u),b:channel(a.b,b.b,u),a:channel(a.a,b.a,u)};}
export function ramp_color(stops:readonly string[],t:number,theme:ThemeTokens|undefined):string|undefined{if(stops.length<2)return undefined;const u=t<0?0:t>1?1:t,pos=u*(stops.length-1);const i=Math.min(Math.floor(pos),stops.length-2),f=pos-i;const a=resolve_color_text(stops[i]??"",theme),b=resolve_color_text(stops[i+1]??"",theme);if(a===undefined||b===undefined)return undefined;const pa=parse_hex(a),pb=parse_hex(b);return pa&&pb?format_hex(mix_rgba(pa,pb,f)):undefined;}
export interface FunctionContext {readonly theme?:ThemeTokens;readonly limits:Limits}
const num=(v:JsonValue|undefined):number|undefined=>typeof v==="number"?v:undefined;
const text_of=(v:JsonValue):string|undefined=>scalar_text(v);

/** Components-v0.1 section 10 list and text helpers. Text positions count Unicode scalars; lower/upper touch ASCII letters only (bit-identical in C++). */
const scalars=(text:string):string[]=>Array.from(text);
const ascii_case=(text:string,upper:boolean):string=>{let out="";for(const c of text){const k=c.charCodeAt(0);out+=c.length===1&&(upper?k>=97&&k<=122:k>=65&&k<=90)?String.fromCharCode(upper?k-32:k+32):c;}return out;};
function list_numbers(args:readonly JsonValue[],name:string):number[]|FunctionOutcome{
 const list=args[0];if(!Array.isArray(list))return bad(`${name} needs a list`);const field=args[1];if(args.length>1&&typeof field!=="string")return bad(`${name} field must be text`);const out:number[]=[];
 for(const item of list){const v=typeof field==="string"?(typeof item==="object"&&item!==null&&!Array.isArray(item)&&Object.hasOwn(item,field)?(item as Readonly<Record<string,JsonValue>>)[field]:undefined):item;if(typeof v!=="number")return bad(`${name} needs numeric list entries`);out.push(v);}return out;
}
function list_function(name:string,args:readonly JsonValue[]):FunctionOutcome{
 const values=list_numbers(args,name);if(!Array.isArray(values))return values as FunctionOutcome;
 if(name==="sum")return checked_number(values.reduce((a,b)=>a+b,0));
 if(!values.length)return bad(`${name} of an empty list`);
 if(name==="min_of")return checked_number(values.reduce((m,v)=>v<m?v:m));if(name==="max_of")return checked_number(values.reduce((m,v)=>v>m?v:m));
 return checked_number(values.reduce((a,b)=>a+b,0)/values.length);
}
/** Evaluate one table function over already evaluated, known arguments. */
export function call_function(name:string,args:readonly JsonValue[],context:FunctionContext):FunctionOutcome{
 const spec=FUNCTIONS[name];if(!spec||args.length<spec.min||args.length>spec.max)return bad(`Invalid call to ${name}`);
 if(name==="concat"){let out="";for(const a of args){const t=text_of(a);if(t===undefined)return bad("concat needs scalar arguments");out+=t;if(utf8_size(out)>context.limits.max_string_bytes)return bad("String result too long","limit_exceeded");}return ok(out);}
 if(name==="len"){const a=args[0];if(typeof a==="string"){let n=0;for(const _c of a)n++;return ok(n);}if(Array.isArray(a))return ok(a.length);return bad("len needs a string or list");}
 if(name==="at"){const a=args[0],key=args[1];
  if(a!==null&&typeof a==="object"&&!Array.isArray(a)){if(typeof key!=="string"||!key||["__proto__","prototype","constructor"].includes(key))return bad("at needs a non-empty safe mapping key");if(utf8_size(key)>context.limits.max_string_bytes)return bad("Mapping key too long","limit_exceeded");return Object.hasOwn(a,key)?ok((a as Readonly<Record<string,JsonValue>>)[key]??null):bad("Mapping key not found");}
  const i=num(key);if(i===undefined||!Number.isInteger(i)||i<0)return bad("at needs a non-negative integer index");if(Array.isArray(a))return i<a.length?ok(a[i]??null):bad("Index out of range");if(typeof a==="string"){let n=0;for(const c of a){if(n===i)return ok(c);n++;}return bad("Index out of range");}return bad("at needs a list, string or mapping");}

 if(name==="sum"||name==="min_of"||name==="max_of"||name==="avg")return list_function(name,args);
 if(name==="join"){const list=args[0],sep=args.length>1?args[1]:"";if(!Array.isArray(list)||typeof sep!=="string")return bad("join needs a list and a separator text");const parts:string[]=[];for(const item of list){const t=text_of(item);if(t===undefined)return bad("join needs scalar list entries");parts.push(t);}const out=parts.join(sep);return utf8_size(out)>context.limits.max_string_bytes?bad("String result too long","limit_exceeded"):ok(out);}
 if(name==="substr"){const t=args[0],a=num(args[1]),n=args.length>2?num(args[2]):undefined;if(typeof t!=="string"||a===undefined||!Number.isInteger(a)||a<0||args.length>2&&(n===undefined||!Number.isInteger(n)||n<0))return bad("substr needs text, a non-negative start and an optional non-negative length");const chars=scalars(t);return ok(chars.slice(a,n===undefined?undefined:a+n).join(""));}
 if(name==="split"){const t=args[0],sep=args[1];if(typeof t!=="string"||typeof sep!=="string"||sep==="")return bad("split needs text and a non-empty separator");const parts=t.split(sep);if(parts.length>context.limits.max_sequence_items)return bad("split produced too many parts","limit_exceeded");return ok(parts);}
 if(name==="contains"){const h=args[0],n=args[1];if(typeof h==="string"&&typeof n==="string")return ok(h.includes(n));if(Array.isArray(h)){return ok(h.some(item=>item===n));}return bad("contains needs text and text, or a list and a scalar");}
 if(name==="lower"||name==="upper"){const t=args[0];return typeof t==="string"?ok(ascii_case(t,name==="upper")):bad(`${name} needs text`);}
 if(name==="fmt"){const v=args[0] as JsonValue;if(args.length===1){const t=text_of(v);return t===undefined?bad("fmt needs a scalar"):ok(t);}const p=num(args[1]);if(typeof v!=="number"||p===undefined||!Number.isInteger(p)||p<0||p>6)return bad("fmt needs a number and precision 0..6");const t=format_number(v,p);return t===undefined?arithmetic("Number outside deterministic formatting range"):ok(t);}
 if(spec.color){
  if(name==="color"||name==="token"){const a=args[0];if(typeof a!=="string")return bad("Color name must be text");if(name==="token"&&(parse_hex(a)||!context.theme||!Object.hasOwn(context.theme.colors,a)&&a!=="transparent"))return bad(`Unknown theme token ${a}`);const c=resolve_color_text(a,context.theme);return c===undefined?bad(`Unknown color ${a}`):ok(c);}
  if(name==="alpha"){const c=typeof args[0]==="string"?resolve_color_text(args[0],context.theme):undefined,a=num(args[1]);const p=c?parse_hex(c):undefined;if(!p||a===undefined)return bad("alpha needs a color and a number");const u=a<0?0:a>1?1:a;return ok(format_hex({...p,a:Math.floor(u*255+0.5)}));}
  if(name==="mix_color"){const ca=typeof args[0]==="string"?resolve_color_text(args[0],context.theme):undefined,cb=typeof args[1]==="string"?resolve_color_text(args[1],context.theme):undefined,t=num(args[2]);const pa=ca?parse_hex(ca):undefined,pb=cb?parse_hex(cb):undefined;if(!pa||!pb||t===undefined)return bad("mix_color needs two colors and a number");return ok(format_hex(mix_rgba(pa,pb,t)));}
  const ramp=typeof args[0]==="string"?context.theme?.ramps?.[args[0]]:undefined,t=num(args[1]);if(!ramp||t===undefined)return bad("Unknown ramp or non-numeric position");const c=ramp_color(ramp,t,context.theme);return c===undefined?bad("Ramp has an invalid stop"):ok(c);
 }
 const n=args.map(num);if(n.some(v=>v===undefined))return bad(`${name} needs numbers`);const a=n as number[];const x=a[0] as number,y=a[1] as number;
 switch(name){
  case "min":return checked_number(a.reduce((m,v)=>v<m?v:m));case "max":return checked_number(a.reduce((m,v)=>v>m?v:m));
  case "clamp":{const lo=a[1] as number,hi=a[2] as number;if(lo>hi)return arithmetic("clamp needs lo <= hi");return checked_number(Math.min(Math.max(x,lo),hi));}
  case "abs":return checked_number(Math.abs(x));case "floor":return checked_number(Math.floor(x));case "ceil":return checked_number(Math.ceil(x));case "trunc":return checked_number(Math.trunc(x));case "round":return checked_number(Math.floor(x+0.5));
  case "sign":return ok(x>0?1:x<0?-1:0);
  case "sqrt":return x<0?arithmetic("sqrt of a negative number"):checked_number(Math.sqrt(x));
  case "pow":{const r=pow_integer(x,y);return r===undefined?arithmetic("pow needs an integer exponent in -64..64 and no zero base with a negative exponent"):checked_number(r);}
  case "sin":return checked_number(sin_degrees(x));case "cos":return checked_number(cos_degrees(x));
  case "tan":{const c=cos_degrees(x);return c===0?arithmetic("tan is undefined here"):checked_number(sin_degrees(x)/c);}
  case "atan2":return checked_number(atan2_degrees(x,y));
  case "pi":return ok(PI);
  case "mix":return checked_number(x+(y-x)*(a[2] as number));
  case "map":{const lo=y,hi=a[2] as number,c=a[3] as number,d=a[4] as number;if(lo===hi)return arithmetic("map needs distinct input bounds");return checked_number((x-lo)*(d-c)/(hi-lo)+c);}
  case "mod":return y===0?arithmetic("mod by zero"):checked_number(floored_mod(x,y));
  case "lerp_angle":{const delta=floored_mod(y-x+180,360)-180;return checked_number(x+delta*(a[2] as number));}
 }
 return bad(`Unknown function ${name}`);
}
