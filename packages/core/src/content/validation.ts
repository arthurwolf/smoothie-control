import {failure,success,type JsonValue,type Limits,type Result,type ScError,type SourceLocation} from "@smoothie-control/contracts";
export type DataObject = Readonly<Record<string,JsonValue>>;
/** Shared typed field reader accumulates the first useful semantic error. */
export class Fields {
 error:ScError|undefined;
 constructor(readonly object:DataObject,readonly path:string,allowed:readonly string[]){for(const k of Object.keys(object))if(!allowed.includes(k))this.reject("unknown_field",`Unknown field ${k}`);}
 reject(code:string,message:string):void{this.error??={code,message,retryable:false,path:this.path};}
 string(key:string,required=false):string|undefined{const v=this.object[key];if(v===undefined){if(required)this.reject("invalid_content",`Missing ${key}`);return undefined;}if(typeof v!=="string"||required&&!v)this.reject("invalid_content",`Expected string ${key}`);return typeof v==="string"?v:undefined;}
 number(key:string,fallback?:number,min=-16777216,max=16777216):number|undefined{const v=this.object[key];if(v===undefined)return fallback;if(typeof v!=="number"||!Number.isFinite(v)||v<min||v>max){this.reject("invalid_content",`Expected bounded number ${key}`);return fallback;}return v;}
 boolean(key:string,fallback?:boolean):boolean|undefined{const v=this.object[key];if(v===undefined)return fallback;if(typeof v!=="boolean"){this.reject("invalid_content",`Expected boolean ${key}`);return fallback;}return v;}
 array(key:string,required=false):readonly JsonValue[]{const v=this.object[key];if(v===undefined&&!required)return [];if(!Array.isArray(v)){this.reject("invalid_content",`Expected array ${key}`);return [];}return v;}
 record(key:string,required=false):DataObject{const v=this.object[key];if(v===undefined&&!required)return {};if(!is_record(v)){this.reject("invalid_content",`Expected mapping ${key}`);return {};}return v;}
 result<T>(value:T):Result<T>{return this.error?{ok:false,error:this.error}:success(value);}
}
/** Distinguish mappings from arrays/null at serialized boundaries. */
export function is_record(value:unknown):value is DataObject{return typeof value==="object"&&value!==null&&!Array.isArray(value);}
/** Only namespaced extension fields are ignorable. */
export function extensions(value:JsonValue|undefined):Result<DataObject|undefined>{if(value===undefined)return success(undefined);if(!is_record(value)||Object.keys(value).some(k=>!k.includes(":")))return failure("invalid_content","Extensions must be namespaced mappings");return success(value);}
/** Deep freeze normalized records; authored values never retain mutable input identities. */
export function freeze<T>(value:T):T{if(value&&typeof value==="object"&&!Object.isFrozen(value)){for(const item of Object.values(value))freeze(item);Object.freeze(value);}return value;}
/** Check exact serialized schema version. */
export function version(fields:Fields):void{if(fields.string("schema_version",true)!=="0.1")fields.reject("unsupported_schema_version","Only schema_version string 0.1 is supported");}

/** Semantic diagnostics retain the document location when a narrower pointer is unavailable. */
export function locate_result<T>(result:Result<T>,locations:Readonly<Record<string,SourceLocation>>,path:string):Result<T>{if(result.ok)return result;const pointer=result.error.details?.content_pointer;const location=locations[typeof pointer==="string"?pointer:""]??locations[""];return {ok:false,error:{...result.error,path,...(location?{source_line:location.source_line,source_column:location.source_column,details:{...result.error.details,byte_offset:location.byte_offset}}:{})}};}
