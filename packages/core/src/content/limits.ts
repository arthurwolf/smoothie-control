import { DEFAULT_LIMITS, failure, success, type JsonValue, type Limits, type Result } from "@smoothie-control/contracts";
/** Reject malformed host budgets before any service allocation. */
export function validate_limits(limits: Limits): Result<Limits> {
 for (const key of Object.keys(DEFAULT_LIMITS) as (keyof Limits)[]) {const value=limits[key];if (!Number.isSafeInteger(value)||value<=0) return failure("invalid_config",`Invalid limit ${key}`);}
 for (const [key,value] of Object.entries(limits)) if (!Number.isSafeInteger(value)||value<=0) return failure("invalid_config",`Invalid limit ${key}`);
 if(limits.max_string_bytes>1048576||limits.max_mapping_properties>65536||limits.max_sequence_items>65536||limits.max_pending_effects>4096||limits.max_navigation_depth>128||limits.max_theme_depth>128||limits.max_package_files>65536||limits.max_actions_per_dispatch>65536||limits.max_dialogs>128||limits.max_draw_primitives>65536||limits.max_dirty_regions>4096||limits.max_depth>128||limits.max_binding_operations>65536||limits.max_binding_depth>128||limits.max_nodes>65536||limits.max_document_bytes>16777216) return failure("invalid_config","Limits exceed portable hard ceilings");
 return success(Object.freeze({...limits}));
}
/** Scalar Unicode validation; no replacement-character repair at boundaries. */
export function is_scalar_text(text:string):boolean { for(let i=0;i<text.length;i++){const c=text.charCodeAt(i);if(c>=0xd800&&c<=0xdbff){const d=text.charCodeAt(++i);if(!(d>=0xdc00&&d<=0xdfff))return false;}else if(c>=0xdc00&&c<=0xdfff)return false;}return true; }
/** Count UTF-8 without allocating an encoded copy. */
export function utf8_size(text:string):number {let size=0;for(const c of text){const n=c.codePointAt(0)??0;size+=n<128?1:n<2048?2:n<65536?3:4;}return size;}
/** Bound and clone arbitrary inert data, stripping host object identities. */
export function validate_json(value:unknown,limits:Limits,depth=0):Result<JsonValue> {
 let budget=limits.max_document_bytes;
 const charge=(bytes:number):boolean=>{budget-=bytes;return budget>=0;};
 const visit=(value:unknown,level:number):Result<JsonValue>=>{
  if(level>limits.max_depth)return failure("limit_exceeded","JSON depth exceeded");
  if(!charge(2))return failure("limit_exceeded","Aggregate data byte budget exceeded");
  if(value===null||typeof value==="boolean")return charge(6)?success(value):failure("limit_exceeded","Aggregate data byte budget exceeded");
  if(typeof value==="number"){if(!charge(14))return failure("limit_exceeded","Aggregate data byte budget exceeded");return Number.isFinite(value)&&(!Number.isInteger(value)||Number.isSafeInteger(value))?success(value):failure("invalid_content","Nonfinite or inexact numeric data");}
  if(typeof value==="string"){const bytes=utf8_size(value);return is_scalar_text(value)&&bytes<=limits.max_string_bytes&&charge(bytes)?success(value):failure("limit_exceeded","Invalid or overlong scalar/aggregate text");}
  if(Array.isArray(value)){if(value.length>limits.max_sequence_items)return failure("limit_exceeded","Sequence too long");const out:JsonValue[]=[];for(const item of value){const r=visit(item,level+1);if(!r.ok)return r;out.push(r.value);}return success(Object.freeze(out));}
  if(typeof value!=="object"||value===undefined||Object.getPrototypeOf(value)!==Object.prototype&&Object.getPrototypeOf(value)!==null)return failure("invalid_content","Expected plain data");
  const entries=Object.entries(value);if(entries.length>limits.max_mapping_properties)return failure("limit_exceeded","Mapping too large");const out:Record<string,JsonValue>=Object.create(null) as Record<string,JsonValue>;
  for(const [key,item] of entries){if(!key||["__proto__","prototype","constructor"].includes(key))return failure("invalid_content","Reserved mapping key");const k=visit(key,level+1);if(!k.ok)return k;const r=visit(item,level+1);if(!r.ok)return r;out[key]=r.value;}return success(Object.freeze(out));
 };return visit(value,depth);
}
