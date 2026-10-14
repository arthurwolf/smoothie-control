import {failure,success,type JsonValue,type Limits,type Result} from "@smoothie-control/contracts";
import {is_scalar_text,utf8_size,validate_json} from "../content/limits.ts";
import {equal_value} from "./binding_evaluator.ts";
/** Copy-on-write data store; readers hold a consistent immutable revision. */
export class StateStore {
 revision=0;private values:Readonly<Record<string,JsonValue>>;
 constructor(defaults:Readonly<Record<string,JsonValue>>={}){this.values=Object.freeze({...defaults});}
 get(key:string):JsonValue|undefined{return Object.hasOwn(this.values,key)?this.values[key]:undefined;}
 snapshot():Readonly<Record<string,JsonValue>>{return this.values;}
 clone():StateStore{const copy=new StateStore(this.values);copy.revision=this.revision;return copy;}
 set(key:string,value:JsonValue,limits:Limits):Result<boolean>{if(!key||!is_scalar_text(key)||utf8_size(key)>limits.max_string_bytes||["__proto__","prototype","constructor"].includes(key))return failure("invalid_content","Invalid state key");if(!Object.hasOwn(this.values,key)&&Object.keys(this.values).length>=limits.max_mapping_properties)return failure("limit_exceeded","State property budget exceeded");const valid=validate_json(value,limits);if(!valid.ok)return valid;const previous=this.values[key];if(previous!==undefined&&equal_value(previous,valid.value))return success(false);const merged=validate_json({...this.values,[key]:valid.value},limits);if(!merged.ok)return merged;if(this.revision>=9007199254740991)return failure("request_exhausted","State revision exhausted");this.values=merged.value as Readonly<Record<string,JsonValue>>;this.revision++;return success(true);}
}
