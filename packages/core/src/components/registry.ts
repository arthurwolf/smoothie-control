import {failure,success,type ComponentDefinition,type ComponentRegistry,type JsonValue,type PropDefinition,type Result} from "@smoothie-control/contracts";
/**
 * Registry loading (components-v0.1 section 5). The registry is generated and checked by contracts/components tooling;
 * the core still validates the shape it consumes because hosts inject it as data (RuntimeConfig.registry).
 */
export const PRIMITIVE_KIND_NAMES:readonly string[]=Object.freeze(["container","text","image","icon","button","value","progress","toggle","number_input","text_input","list","canvas","svg"]);
const KIND=/^[a-z][a-z0-9_]*$/u;
const PROP_TYPES=new Set(["number","integer","boolean","string","text","enum","color","length","state_key","asset","icon","expression","action","actions","object","any"]);
const MAX_COMPONENTS=512,MAX_NODES=2_000_000,MAX_DEPTH=48;
export const COMMON_FIELDS:readonly string[]=Object.freeze(["layout","style","a11y","visible_when","enabled_when","bindings","events","on_change","extensions"]);
const is_record=(v:unknown):v is Readonly<Record<string,unknown>>=>typeof v==="object"&&v!==null&&!Array.isArray(v);
function shape(value:unknown,depth:number,budget:{n:number}):string|undefined{
 if(++budget.n>MAX_NODES)return "registry is too large";if(depth>MAX_DEPTH)return "registry nesting is too deep";
 if(Array.isArray(value)){for(const v of value){const r=shape(v,depth+1,budget);if(r)return r;}return undefined;}
 if(is_record(value)){for(const [k,v] of Object.entries(value)){if(k==="__proto__"||k==="constructor"||k==="prototype")return `forbidden key ${k}`;const r=shape(v,depth+1,budget);if(r)return r;}return undefined;}
 if(typeof value==="number"&&!Number.isFinite(value))return "non-finite number";
 return typeof value==="string"||typeof value==="number"||typeof value==="boolean"||value===null?undefined:"non-JSON value";
}
function check_prop(prop:unknown,where:string,list_types:ReadonlySet<string>):string|undefined{
 if(!is_record(prop)||typeof prop.type!=="string")return `${where} needs a type`;
 const list=/^list<([a-z][a-z0-9_]*)>$/u.exec(prop.type);
 if(!list&&!PROP_TYPES.has(prop.type))return `${where} has unknown type ${prop.type}`;
 if(list&&(typeof prop.max_items!=="number"||!Number.isInteger(prop.max_items)||prop.max_items<0||prop.max_items>1024))return `${where} list needs max_items 0..1024`;
 if(prop.type==="enum"&&!(Array.isArray(prop.values)||is_record(prop.values)))return `${where} enum needs values`;
 if(prop.type==="object"){if(!is_record(prop.fields))return `${where} object needs fields`;for(const [k,v] of Object.entries(prop.fields)){const r=check_prop(v,`${where}.${k}`,list_types);if(r)return r;}}
 return undefined;
}
function check_component(kind:string,def:unknown):string|undefined{
 if(!is_record(def))return `${kind}: not a mapping`;
 if(def.kind!==kind)return `${kind}: kind field mismatch`;
 if(!is_record(def.expand)||typeof def.expand.kind!=="string")return `${kind}: expand must be a template node`;
 const list_types=new Set(Object.keys(is_record(def.types)?def.types:{}));
 if(def.props!==undefined){if(!is_record(def.props))return `${kind}: props must be a mapping`;for(const [name,prop] of Object.entries(def.props)){if(!/^[a-z][a-z0-9_]*$/u.test(name))return `${kind}: bad prop name ${name}`;const r=check_prop(prop,`${kind}.props.${name}`,list_types);if(r)return r;}}
 for(const section of ["variants","sizes"] as const){const s=def[section];if(s===undefined)continue;if(!is_record(s)||typeof s.default!=="string"||!is_record(s.values)||!Object.hasOwn(s.values,s.default))return `${kind}: ${section} needs a default that is one of its values`;}
 if(def.parts!==undefined&&!is_record(def.parts))return `${kind}: parts must be a mapping`;
 if(def.slots!==undefined&&!is_record(def.slots))return `${kind}: slots must be a mapping`;
 if(def.state!==undefined){if(!is_record(def.state))return `${kind}: state must be a mapping`;for(const [n,s] of Object.entries(def.state))if(!is_record(s)||(s.scope!=="screen"&&s.scope!=="session"))return `${kind}.state.${n}: scope must be screen or session`;}
 if(def.events!==undefined&&!is_record(def.events))return `${kind}: events must be a mapping`;
 return undefined;
}
/** Validate an injected registry. Returns it unchanged (the structure is immutable by convention). */
export function validate_registry(value:unknown):Result<ComponentRegistry>{
 if(!is_record(value)||!is_record(value.components))return failure("invalid_config","Registry must be {components: {...}}");
 if(value.schema_version!==undefined&&value.schema_version!=="0.1")return failure("unsupported_schema_version","Only registry schema_version 0.1 is supported");
 const problem=shape(value,0,{n:0});if(problem)return failure("invalid_config",`Registry: ${problem}`);
 const names=Object.keys(value.components);if(names.length>MAX_COMPONENTS)return failure("limit_exceeded","Registry has too many components");
 for(const kind of names){
  if(!KIND.test(kind)||PRIMITIVE_KIND_NAMES.includes(kind))return failure("invalid_config",`Registry kind ${kind} is invalid or reserved`);
  const r=check_component(kind,value.components[kind]);if(r)return failure("invalid_config",`Registry: ${r}`);
 }
 return success(value as unknown as ComponentRegistry);
}
/** Lookup guarded against prototype keys; primitives always win over registry kinds. */
export function find_component(registry:ComponentRegistry|undefined,kind:string):ComponentDefinition|undefined{
 if(!registry||PRIMITIVE_KIND_NAMES.includes(kind)||!Object.hasOwn(registry.components,kind))return undefined;
 return registry.components[kind];
}
/** Prop definitions with named object types resolved on demand. */
export function enum_members(prop:PropDefinition):readonly string[]{return Array.isArray(prop.values)?prop.values as readonly string[]:Object.keys(prop.values ?? {});}
export function enum_row(prop:PropDefinition,member:string):Readonly<Record<string,string|number|boolean>>|undefined{return !Array.isArray(prop.values)&&prop.values&&Object.hasOwn(prop.values,member)?(prop.values as Readonly<Record<string,Readonly<Record<string,string|number|boolean>>>>)[member]:undefined;}
export type {JsonValue};
