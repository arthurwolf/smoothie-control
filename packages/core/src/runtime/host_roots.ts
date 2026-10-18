import type {HostRoot,JsonValue} from "@smoothie-control/contracts";
/** Host-owned binding roots that a host replaces wholesale through `host_root_changed`. */
export const HOST_ROOTS:readonly HostRoot[]=["settings","network","live"];
export function is_host_root(root:string):root is HostRoot{return HOST_ROOTS.includes(root as HostRoot)}
const is_object=(value:JsonValue):value is Readonly<Record<string,JsonValue>>=>typeof value==="object"&&value!==null&&!Array.isArray(value);
/**
 * Copy-on-write assignment of a dotted `set_setting` key into the settings root. A non-object root or intermediate
 * value is replaced by an object so the write always lands; callers have validated the key grammar, so no segment can
 * be a prototype name. The input is never mutated (the runtime model shares unchanged subtrees across transactions).
 */
export function with_setting(root:JsonValue,key:string,value:JsonValue):JsonValue{
 const assign=(node:JsonValue,segments:readonly string[]):JsonValue=>{const [head,...rest]=segments;if(head===undefined)return value;const base:Record<string,JsonValue>=is_object(node)?{...node}:{};base[head]=assign(base[head]??null,rest);return base;};
 return assign(root,key.split("."));
}
