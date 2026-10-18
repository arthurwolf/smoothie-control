import {DEFAULT_LIMITS,failure,success,type DrawItem,type JsonValue,type Limits,type Result} from "@smoothie-control/contracts";
import {parse_binding} from "../state/binding_parser.ts";
import {flatten_path} from "../render/path_data.ts";
import {normalize_content_path} from "./path_rules.ts";
import {is_record} from "./validation.ts";
/**
 * Authored draw vocabulary (components-v0.1 section 3). Values are plain JSON: numbers, or strings starting with "="
 * which are expressions parsed in the draw scope at decode time so mistakes surface early with a location.
 */
const STROKE=["color","stroke","stroke_width","opacity","dash","cap","join"] as const;
const FILL=["color","fill","stroke","stroke_width","opacity","dash","cap","join"] as const;
const FIELDS:Readonly<Record<string,readonly string[]>>={
 rect:["x","y","width","height",...FILL],rounded_rect:["x","y","width","height","radius",...FILL],
 line:["points","width",...STROKE],polyline:["points","width",...STROKE],polygon:["points",...FILL],triangle:["points",...FILL],
 circle:["x","y","radius",...FILL],ellipse:["x","y","rx","ry",...FILL],arc:["x","y","radius","start_angle","end_angle",...FILL],
 ring:["x","y","radius","thickness","start_angle","end_angle",...FILL],path:["d",...FILL],
 text:["x","y","text","text_role","color","fill","anchor","baseline","opacity"],image:["x","y","width","height","asset","opacity"],
 gradient_rect:["x","y","width","height","from","to","direction","opacity"],group:["transform","clip","draw","opacity"],repeat:["var","count","items"],
};
const NUMERIC=new Set(["x","y","width","height","radius","rx","ry","start_angle","end_angle","thickness","stroke_width","opacity","count"]);
const COLORS=new Set(["color","fill","stroke","from","to"]);
export const DRAW_KIND_NAMES:readonly string[]=Object.keys(FIELDS);
interface Budget {count:number}
const expression=(text:string,limits:Limits,where:string):Result<true>=>{const parsed=parse_binding(text.slice(1),limits,"draw");return parsed.ok?success(true):{ok:false,error:{...parsed.error,message:`${where}: ${parsed.error.message}`}};};
const bad=(where:string,message:string):Result<never>=>failure("invalid_content",`${where}: ${message}`);
function number_value(value:JsonValue|undefined,where:string,limits:Limits):Result<true>{
 if(typeof value==="number")return Number.isFinite(value)&&Math.abs(value)<=16777216?success(true):bad(where,"number out of range");
 if(typeof value==="string"&&value.startsWith("="))return expression(value,limits,where);
 return bad(where,"expected a number or an \"=\" expression");
}
function text_value(value:JsonValue|undefined,where:string,limits:Limits):Result<true>{
 if(typeof value!=="string"||value.length>limits.max_string_bytes)return bad(where,"expected bounded text");
 return value.startsWith("=")?expression(value,limits,where):success(true);
}
function point_list(value:JsonValue|undefined,kind:string,where:string,limits:Limits):Result<true>{
 const minimum=kind==="line"||kind==="polyline"?2:3;
 if(!Array.isArray(value)||value.length<minimum||value.length>limits.max_sequence_items||kind==="triangle"&&value.length!==3)return bad(where,kind==="triangle"?"triangle needs exactly 3 points":`needs ${minimum} to ${limits.max_sequence_items} points`);
 if(kind==="line"&&value.length!==2&&value.length<2)return bad(where,"line needs points");
 for(const p of value){if(!is_record(p)||Object.keys(p).some(k=>k!=="x"&&k!=="y"))return bad(where,"point must be {x,y}");for(const k of ["x","y"]){const r=number_value(p[k],`${where}.${k}`,limits);if(!r.ok)return r;}}
 return success(true);
}
function pair(value:JsonValue|undefined,where:string,limits:Limits):Result<true>{
 if(!Array.isArray(value)||value.length!==2)return bad(where,"expected [a, b]");for(const v of value){const r=number_value(v,where,limits);if(!r.ok)return r;}return success(true);
}
function item(value:JsonValue,limits:Limits,budget:Budget,depth:number,where:string):Result<true>{
 const max_depth=limits.max_group_depth??DEFAULT_LIMITS.max_group_depth,max_items=limits.max_draw_primitives;
 if(++budget.count>max_items)return failure("limit_exceeded","Draw item budget exceeded");
 if(!is_record(value)||typeof value.kind!=="string")return bad(where,"draw item must be a mapping with kind");
 const allowed=FIELDS[value.kind];if(!allowed||!Object.hasOwn(FIELDS,value.kind))return bad(where,`unknown draw kind ${value.kind}`);
 for(const key of Object.keys(value))if(key!=="kind"&&key!=="if"&&!allowed.includes(key))return failure("unknown_field",`${where}: unknown field ${key}`);
 const guard=value.if;if(guard!==undefined){if(typeof guard==="string"){if(!guard.startsWith("="))return bad(`${where}.if`,"if must be a boolean, a number or an \"=\" expression");const r=expression(guard,limits,`${where}.if`);if(!r.ok)return r;}else if(typeof guard!=="boolean"&&typeof guard!=="number")return bad(`${where}.if`,"if must be a boolean, a number or an \"=\" expression");}
 const kind=value.kind;
 for(const key of allowed){const v=value[key];if(v===undefined)continue;const here=`${where}.${key}`;
  if(key==="points"){const r=point_list(v,kind,here,limits);if(!r.ok)return r;continue;}
  if(key==="dash"){const r=pair(v,here,limits);if(!r.ok)return r;continue;}
  if(key==="draw"||key==="items"){if(!Array.isArray(v)||v.length>max_items)return bad(here,"expected a list of draw items");if(depth+1>max_depth)return failure("limit_exceeded",`${where}: group nesting exceeds ${max_depth}`);for(let i=0;i<v.length;i++){const r=item(v[i] as JsonValue,limits,budget,depth+1,`${here}[${i}]`);if(!r.ok)return r;}continue;}
  if(key==="transform"){if(!is_record(v)||Object.keys(v).some(k=>!["translate","rotate","scale"].includes(k)))return bad(here,"transform allows translate, rotate, scale");if(v.translate!==undefined){const r=pair(v.translate,`${here}.translate`,limits);if(!r.ok)return r;}if(v.rotate!==undefined){const r=number_value(v.rotate,`${here}.rotate`,limits);if(!r.ok)return r;}if(v.scale!==undefined){const r=Array.isArray(v.scale)?pair(v.scale,`${here}.scale`,limits):number_value(v.scale,`${here}.scale`,limits);if(!r.ok)return r;}continue;}
  if(key==="clip"){if(!is_record(v)||Object.keys(v).some(k=>!["x","y","width","height"].includes(k)))return bad(here,"clip needs x y width height");for(const k of ["x","y","width","height"]){const r=number_value(v[k],`${here}.${k}`,limits);if(!r.ok)return r;}continue;}
  if(key==="asset"){if(typeof v!=="string")return bad(here,"asset must be a content path");const p=normalize_content_path(v);if(!p.ok)return p;continue;}
  if(key==="cap"){if(!["butt","round","square"].includes(v as string))return bad(here,"cap must be butt, round or square");continue;}
  if(key==="join"){if(!["miter","round","bevel"].includes(v as string))return bad(here,"join must be miter, round or bevel");continue;}
  if(key==="anchor"){if(!["start","middle","end"].includes(v as string))return bad(here,"anchor must be start, middle or end");continue;}
  if(key==="baseline"){if(!["top","middle","bottom","alphabetic"].includes(v as string))return bad(here,"baseline must be top, middle, bottom or alphabetic");continue;}
  if(key==="direction"){if(!["horizontal","vertical"].includes(v as string))return bad(here,"direction must be horizontal or vertical");continue;}
  if(key==="var"){if(!["i","j","k"].includes(v as string))return bad(here,"var must be i, j or k");continue;}
  if(key==="text_role"){if(typeof v!=="string"||!v)return bad(here,"text_role must be a name");continue;}
  if(key==="d"){const r=text_value(v,here,limits);if(!r.ok)return r;if(!(v as string).startsWith("=")){const flat=flatten_path(v as string,limits.max_path_segments??DEFAULT_LIMITS.max_path_segments,limits.max_flattened_points??DEFAULT_LIMITS.max_flattened_points);if(!flat.ok)return failure(flat.code,`${here}: ${flat.message} at offset ${flat.offset}`);}continue;}
  if(COLORS.has(key)||key==="text"){const r=text_value(v,here,limits);if(!r.ok)return r;continue;}
  if(key==="count"&&typeof v==="number"&&(!Number.isInteger(v)||v<0||v>(limits.max_repeat_count??DEFAULT_LIMITS.max_repeat_count)))return failure("limit_exceeded",`${here}: repeat count must be an integer 0..${limits.max_repeat_count??DEFAULT_LIMITS.max_repeat_count}`);
  if(NUMERIC.has(key)){const r=number_value(v,here,limits);if(!r.ok)return r;continue;}
 }
 const need=(keys:readonly string[]):Result<true>=>{for(const k of keys)if(value[k]===undefined)return bad(where,`${kind} requires ${k}`);return success(true)};
 const required:Readonly<Record<string,readonly string[]>>={rect:["x","y","width","height"],rounded_rect:["x","y","width","height"],line:["points"],polyline:["points"],polygon:["points"],triangle:["points"],circle:["x","y","radius"],ellipse:["x","y","rx","ry"],arc:["x","y","radius","start_angle","end_angle"],ring:["x","y","radius","thickness"],path:["d"],text:["x","y","text"],image:["x","y","width","height","asset"],gradient_rect:["x","y","width","height","from","to"],group:["draw"],repeat:["count","items"]};
 return need(required[kind] ?? []);
}
/** Validate an authored draw list. The value is returned unchanged (immutable JSON), only checked. */
export function decode_draw(value:JsonValue|undefined,limits:Limits,where="draw"):Result<readonly DrawItem[]|undefined>{
 if(value===undefined)return success(undefined);
 if(!Array.isArray(value))return failure("invalid_content",`${where} must be a list`);
 if(value.length>limits.max_draw_primitives)return failure("limit_exceeded","Draw primitive budget exceeded");
 const budget:Budget={count:0};
 for(let i=0;i<value.length;i++){const r=item(value[i] as JsonValue,limits,budget,0,`${where}[${i}]`);if(!r.ok)return r;}
 return success(value as unknown as readonly DrawItem[]);
}
