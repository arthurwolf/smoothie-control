import type { AxisLimits, MachineProfile, OutputMapping, Result, TransportConfig } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import type { BrowserDatabase } from './browser_database';
function object(value:unknown):value is Record<string,unknown>{return value!==null&&typeof value==='object'&&!Array.isArray(value);}
function string_map(value:unknown):Result<Record<string,string>>{
 if(!object(value)||Object.keys(value).length>32)return failure('invalid_profile','Profile maps require at most 32 entries.',false);
 const result:Record<string,string>={};for(const [key,item]of Object.entries(value)){if(['__proto__','constructor','prototype'].includes(key)||!/^[a-zA-Z0-9_.-]{1,64}$/.test(key)||typeof item!=='string'||item.length>64)return failure('invalid_profile','Profile map has an invalid key or value.',false);result[key]=item;}return success(result);
}
/** Parse host configuration only. Machine service remains the dialect/capability authority. */
export function parse_connection_profile(text:string):Result<MachineProfile>{
 if(new TextEncoder().encode(text).byteLength>32768)return failure('profile_limit','Connection profile exceeds 32 KiB.',false);
 let value:unknown;try{value=JSON.parse(text);}catch{return failure('invalid_profile','Connection profile must be a JSON object.',false);}
 if(!object(value)||typeof value.id!=='string'||!/^[a-zA-Z0-9_.-]{1,64}$/.test(value.id)||value.family!=='smoothieware'||!['v1','v2','unknown'].includes(String(value.firmware_generation))||!object(value.transport)||!object(value.capabilities))return failure('invalid_profile','Connection profile needs an ID, Smoothieware family, generation, transport and capabilities.',false);
 const axes=string_map(value.axis_map);if(!axes.ok)return axes;const units=string_map(value.units);if(!units.ok)return units;
 const capabilities:Record<string,boolean>={};if(Object.keys(value.capabilities).length>128)return failure('profile_limit','Too many configured capabilities.',false);
 for(const [key,item]of Object.entries(value.capabilities)){if(['__proto__','constructor','prototype'].includes(key)||!/^[a-zA-Z0-9_.-]{1,128}$/.test(key)||typeof item!=='boolean')return failure('invalid_profile','Capabilities must be named boolean values.',false);capabilities[key]=item;}
 const raw=value.transport;let transport:TransportConfig;
 if(raw.kind==='serial'){if(typeof raw.baud_rate!=='number'||!Number.isSafeInteger(raw.baud_rate)||raw.baud_rate<1||raw.baud_rate>4000000)return failure('invalid_profile','Serial profile requires its documented baud rate.',false);transport={kind:'serial',baud_rate:raw.baud_rate};}
 else if(raw.kind==='http'||raw.kind==='websocket'){
  const endpoint=raw.kind==='http'?raw.base_url:raw.url;if(typeof endpoint!=='string'||endpoint.length>2048)return failure('invalid_profile','Profile endpoint is invalid.',false);
  try{const url=new URL(endpoint);if(url.username||url.password||url.search||url.hash||!(raw.kind==='http'?['http:','https:']:['ws:','wss:']).includes(url.protocol))return failure('invalid_profile','Use a credential-free documented controller URL without query parameters.',false);transport=raw.kind==='http'?{kind:'http',base_url:url.href}:{kind:'websocket',url:url.href};}catch{return failure('invalid_profile','Profile endpoint is not an absolute URL.',false);}
 }else return failure('invalid_profile','Profile transport is unsupported.',false);
 if(value.firmware_version!==undefined&&(typeof value.firmware_version!=='string'||value.firmware_version.length>128))return failure('invalid_profile','Firmware version is invalid.',false);
 const axis_limits:Record<string,AxisLimits>={};
 if(value.axis_limits!==undefined){if(!object(value.axis_limits)||Object.keys(value.axis_limits).length>6)return failure('invalid_profile','Axis limits require at most six axes.',false);for(const [axis,limits]of Object.entries(value.axis_limits)){if(!Object.hasOwn(axes.value,axis)||!object(limits))return failure('invalid_profile','Axis limit has no mapped axis.',false);const record: {min?:number;max?:number;max_feed_rate?:number}={};for(const field of ['min','max','max_feed_rate'] as const){const item=limits[field];if(item===undefined)continue;if(typeof item!=='number'||!Number.isFinite(item)||Math.abs(item)>16777216||field==='max_feed_rate'&&item<=0)return failure('invalid_profile','Axis limit is invalid.',false);record[field]=item;}if(record.min!==undefined&&record.max!==undefined&&record.min>record.max)return failure('invalid_profile','Axis minimum exceeds maximum.',false);axis_limits[axis]=record;}}
 const output_map:OutputMapping[]=[];
 if(value.output_map!==undefined){if(!Array.isArray(value.output_map)||value.output_map.length>16)return failure('invalid_profile','Output map exceeds 16 entries.',false);const ids=new Set<string>();for(const output of value.output_map){if(!object(output)||typeof output.id!=='string'||!/^[a-zA-Z0-9_.-]{1,64}$/.test(output.id)||ids.has(output.id)||!['spindle','heater','fan'].includes(String(output.kind))||typeof output.unit!=='string'||output.unit.length>32||typeof output.min!=='number'||typeof output.max!=='number'||!Number.isFinite(output.min)||!Number.isFinite(output.max)||output.min>output.max||!object(output.write)||typeof output.write.on_code!=='string'||!(/^M[0-9]{1,4}$/.test(output.write.on_code)||output.kind==='fan'&&/^M106\.[1-9][0-9]{0,2}$/.test(output.write.on_code))||output.write.parameter!=='S'||output.write.off_code!==undefined&&(typeof output.write.off_code!=='string'||!(/^M[0-9]{1,4}$/.test(output.write.off_code)||output.kind==='fan'&&/^M107\.[1-9][0-9]{0,2}$/.test(output.write.off_code)))||output.readable!==undefined&&typeof output.readable!=='boolean')return failure('invalid_profile','Output mapping requires bounded values and documented fixed M codes.',false);ids.add(output.id);output_map.push({id:output.id,kind:output.kind as OutputMapping['kind'],unit:output.unit,min:output.min,max:output.max,write:{on_code:output.write.on_code,parameter:'S',...(typeof output.write.off_code==='string'?{off_code:output.write.off_code}:{})},...(typeof output.readable==='boolean'?{readable:output.readable}:{})});}}
 return success({id:value.id,family:'smoothieware',firmware_generation:value.firmware_generation as MachineProfile['firmware_generation'],...(typeof value.firmware_version==='string'?{firmware_version:value.firmware_version}:{}),transport,capabilities,axis_map:axes.value,units:units.value,...(value.axis_limits===undefined?{}:{axis_limits}),...(value.output_map===undefined?{}:{output_map})});
}
/** Persistent profiles never contain port tokens, authorization grants or command queues. */
export class ConnectionProfiles {
 constructor(private readonly database:BrowserDatabase){}
 async list():Promise<Result<readonly MachineProfile[]>>{
  try{const record=await this.database.settings.get('connections.v1');if(!record)return success([]);if(record.version!==1)return failure('profile_version','Saved connection profile version is unsupported.',false);const values:unknown=JSON.parse(record.value);if(!Array.isArray(values)||values.length>16)return failure('invalid_profiles','Saved connection profiles are invalid.',false);const result:MachineProfile[]=[];for(const value of values){const parsed=parse_connection_profile(JSON.stringify(value));if(!parsed.ok)return parsed;result.push(parsed.value);}return success(result);}
  catch(error){return {ok:false,error:boundary_error(error,'Read saved connection profiles')};}
 }
 async save(profile:MachineProfile):Promise<Result<void>>{
  const parsed=parse_connection_profile(JSON.stringify(profile));if(!parsed.ok)return parsed;
  try{let outcome:Result<void>=success(undefined);await this.database.transaction('rw',this.database.settings,async()=>{const previous=await this.list();if(!previous.ok){outcome=previous;return;}const values=previous.value.filter(value=>value.id!==parsed.value.id);if(values.length>=16){outcome=failure('profile_limit','At most 16 named connection profiles can be saved.',false);return;}await this.database.settings.put({key:'connections.v1',version:1,value:JSON.stringify([...values,parsed.value])});});return outcome;}
  catch(error){return {ok:false,error:boundary_error(error,'Save connection profile')};}
 }
}
