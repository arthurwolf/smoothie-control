import type {JsonValue,Limits,ListItem} from '@smoothie-control/contracts';
/** Bound entry data is inert and bounded. Duplicate keys never select an arbitrary entry. */
export function configurable_items(value:JsonValue,limits:Limits):readonly ListItem[]|undefined {
 if(!Array.isArray(value)||value.length>limits.max_sequence_items)return undefined;
 const keys=new Set<string>();const entries:ListItem[]=[];const encoder=new TextEncoder();
 for(const item of value){
  if(item===null||typeof item!=='object'||Array.isArray(item))return undefined;
  if(Object.keys(item).some(key=>!['key','text','value'].includes(key)))return undefined;
  if(typeof item.key!=='string'||!item.key||typeof item.text!=='string'||!item.text||encoder.encode(item.key).length>limits.max_string_bytes||encoder.encode(item.text).length>limits.max_string_bytes||keys.has(item.key))return undefined;
  keys.add(item.key);entries.push({key:item.key,text:item.text,...(Object.hasOwn(item,'value')?{value:item.value!}:{})});
 }
 return entries;
}
