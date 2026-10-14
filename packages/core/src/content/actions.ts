import {failure,success,type Action,type DialogDefinition,type JsonValue,type Limits,type MachineIntent,type Result} from "@smoothie-control/contracts";
import {Fields,freeze,is_record} from "./validation.ts";
import {normalize_content_path} from "./path_rules.ts";
/** Decode intents only, never content-supplied grants or host identities. */
export function decode_intent(value:JsonValue):Result<MachineIntent>{
 if(!is_record(value))return failure("invalid_content","Machine intent must be a mapping");const kind=value.kind;const fields:Readonly<Record<string,readonly string[]>>={connect:[],disconnect:[],refresh_status:[],query:["query_kind"],home:["axes"],jog:["axis","delta","feed_rate"],set_output:["output_id","value","unit"],job_list:[],job_select:["path"],job_start:[],job_pause:[],job_resume:[],job_cancel:[],stop:[],console_command:["text"]};
 if(typeof kind!=="string"||!Object.hasOwn(fields,kind))return failure("invalid_content","Unknown machine intent");const f=new Fields(value,"intent",["kind",...(fields[kind]??[])]);
 for(const k of fields[kind]??[]){if(k==="axes"){if(f.array(k,true).some(x=>typeof x!=="string"||!x))f.reject("invalid_content","Invalid axis list");}else if(["delta","feed_rate","value"].includes(k)){if(f.number(k,undefined,k==="feed_rate"?Number.MIN_VALUE:-16777216)===undefined)f.reject("invalid_content",`Missing ${k}`);}else f.string(k,true);}
 return f.result(freeze(value as unknown as MachineIntent));
}
/** Validate a bounded modal specification independently from its owner. */
export function decode_dialog(value:JsonValue,limits:Limits):Result<DialogDefinition>{
 if(!is_record(value))return failure("invalid_content","Dialog must be a mapping");const f=new Fields(value,"dialog",["id","text","choices","cancelable","input"]);f.string("id",true);f.string("text",true);f.boolean("cancelable");const ids=new Set<string>();const choices=f.array("choices",true);if(!choices.length||choices.length>limits.max_sequence_items)f.reject("limit_exceeded","Dialog choices required and bounded");for(const c of choices){if(!is_record(c)){f.reject("invalid_content","Invalid choice");continue;}const cf=new Fields(c,"dialog.choice",["id","label"]);const id=cf.string("id",true);cf.string("label",true);if(id&&ids.has(id))cf.reject("invalid_content","Duplicate choice");if(id)ids.add(id);if(cf.error)f.error??=cf.error;}
 if(value.input!==undefined){const input=f.record("input");const i=new Fields(input,"dialog.input",["kind","max_length","min","max"]);if(!["text","number"].includes(i.string("kind",true)??""))i.reject("invalid_content","Unknown dialog input");const max_length=i.number("max_length",undefined,1,limits.max_string_bytes);if(max_length!==undefined&&!Number.isInteger(max_length))i.reject("invalid_content","Integer max_length required");const min=i.number("min"),max=i.number("max");if(min!==undefined&&max!==undefined&&min>max)i.reject("invalid_content","Invalid dialog range");if(i.error)f.error??=i.error;}
 return f.result(freeze({...value,cancelable:value.cancelable??false} as unknown as DialogDefinition));
}
/** Normalize actions without performing state writes or I/O. */
export function decode_actions(value:JsonValue|undefined,limits:Limits):Result<readonly Action[]>{
 if(value===undefined)return success([]);if(!Array.isArray(value)||value.length>limits.max_actions_per_dispatch)return failure("limit_exceeded","Invalid action collection");const out:Action[]=[];
 for(const item of value){if(!is_record(item))return failure("invalid_content","Action must be a mapping");const kind=item.kind;const allowed:Readonly<Record<string,readonly string[]>>={navigate:["target","mode"],back:[],set_state:["scope","key","value"],run_plugin:["plugin_id","entry","payload"],machine_request:["intent"],play_sound:["asset","tone"],show_dialog:["dialog"],close_dialog:["dialog_id","result"]};if(typeof kind!=="string"||!Object.hasOwn(allowed,kind))return failure("invalid_content","Unknown action kind");const f=new Fields(item,"action",["kind",...(allowed[kind]??[])]);let normalized:Action;
 switch(kind){case "navigate":{const p=normalize_content_path(f.string("target",true)??"");if(!p.ok)return p;const mode=f.string("mode")??"push";if(mode!=="push"&&mode!=="replace")return failure("invalid_content","Invalid navigation mode");normalized={kind,target:p.value,mode};break;}
 case "back":normalized={kind};break;
 case "set_state":{const scope=f.string("scope",true);const key=f.string("key",true)??"";if(scope!=="screen"&&scope!=="session"||!key||["__proto__","constructor","prototype"].includes(key)||item.value===undefined)return failure("invalid_content","Invalid state assignment");normalized={kind,scope,key,value:item.value};break;}
 case "run_plugin":normalized={kind,plugin_id:f.string("plugin_id",true)??"",entry:f.string("entry",true)??"",...(item.payload!==undefined?{payload:item.payload}:{})};break;
 case "machine_request":{const r=decode_intent(item.intent??null);if(!r.ok)return r;normalized={kind,intent:r.value};break;}
 case "play_sound":{const asset=f.string("asset");if(asset!==undefined){const p=normalize_content_path(asset);if(!p.ok)return p;}let tone: {frequency_hz:number;duration_ms:number}|undefined;if(item.tone!==undefined){const t=new Fields(f.record("tone"),"tone",["frequency_hz","duration_ms"]);tone={frequency_hz:t.number("frequency_hz",undefined,20,20000)??0,duration_ms:t.number("duration_ms",undefined,1,60000)??0};if(!tone.frequency_hz||!tone.duration_ms)t.reject("invalid_content","Tone requires frequency and duration");if(t.error)return {ok:false,error:t.error};}if(Boolean(asset)===Boolean(tone))return failure("invalid_content","Sound requires exactly one asset or tone");normalized={kind,...(asset?{asset}:{}),...(tone?{tone}:{})};break;}
 case "show_dialog":{const d=decode_dialog(item.dialog??null,limits);if(!d.ok)return d;normalized={kind,dialog:d.value};break;}
 case "close_dialog":normalized={kind,dialog_id:f.string("dialog_id",true)??"",...(item.result!==undefined?{result:item.result}:{})};break;
 default:return failure("invalid_content","Invalid action");}
 if(f.error)return {ok:false,error:f.error};out.push(freeze(normalized));
 }return success(Object.freeze(out));
}
