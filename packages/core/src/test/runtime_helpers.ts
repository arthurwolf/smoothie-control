// Ours
import { DEFAULT_LIMITS, success, type CoreEffect, type CoreEvent, type NodeDefinition, type RenderFrame, type Result, type Runtime, type RuntimeConfig, type ScreenDefinition } from "@smoothie-control/contracts";
import { create_runtime, decode_theme } from "../index.ts";

/** Behaviour tests drive the public engine: the C++ core compiled to Wasm. */

export const encode = (text:string):Uint8Array => new TextEncoder().encode(text);
export const theme = required(decode_theme(new Uint8Array(await Bun.file(new URL("../../../../themes/light.yaml",import.meta.url)).arrayBuffer()),DEFAULT_LIMITS));
/** Surface actual service failures at the calling test assertion. */
export function required<T>(result:Result<T>):T {if(!result.ok)throw new Error(`${result.error.code}: ${result.error.message}`);return result.value;}
/** Explicit test-only viewport and deterministic measurement boundary. */
export function config(overrides:Partial<RuntimeConfig>={}):RuntimeConfig {
 return {limits:DEFAULT_LIMITS,viewport:{width:320,height:240,scale:1,shape:"rect",density:1,orientation:"landscape",safe_insets:{top:0,right:0,bottom:0,left:0}},theme,capabilities:{motion:true},measurement_port:{measure_text:request=>success({width:request.text.length*8,height:16,baseline:12}),measure_asset:()=>success({width:32,height:32})},...overrides};
}
/** These screen records are isolated test fixtures, never product package content. */
export function screen(id:string,children:readonly NodeDefinition[]=[],extra:Partial<ScreenDefinition>={}):ScreenDefinition {
 return {schema_version:"0.1",id,root:{id:"root",kind:"container",children},...extra};
}
/** Require the complete frame returned by a mutation, rather than inspecting internals. */
export function frame(effects:readonly CoreEffect[]):RenderFrame {
 const render=effects.find(effect=>effect.kind==="render");
 if(!render||render.kind!=="render") {
  const diagnostics=effects.flatMap(effect=>effect.kind==="diagnostic"?[`${effect.error.code} ${effect.error.path??""}:${effect.error.source_line??"?"}:${effect.error.source_column??"?"}: ${effect.error.message}`]:[]);
  throw new Error(diagnostics.length?`Expected a rendered frame; ${diagnostics.join("; ")}`:"Expected a rendered frame");
 }
 return render.frame;
}
/** Read a checked-out screen using the same family and shared roots as the staged card. */
export function authored_screen_bytes(request:Extract<CoreEffect,{kind:"read_content"}>):Promise<Uint8Array> {
 const relative=request.path.startsWith("shared/")
  ? `shared-screens/${request.path.slice("shared/".length)}`
  : `interface-sets/${request.interface_id}/${request.path}`;
 return Bun.file(new URL(`../../../../examples/${relative}`,import.meta.url)).bytes();
}
/** `universal-large` ships only rectangles of at least 600 x 400; smaller displays are not part of that set. */
export const supported_size=(family:string,width:number,height:number):boolean=>family!=="universal-large"||(width>=600&&height>=400);
/** True when a requested content path is the named screen or its shared copy (`-alt` marks a second shared variant). */
export function path_matches(requested:string,name:string):boolean {
 const strip=(value:string)=>value.replace(/-alt\.yaml$/,".yaml");
 return requested===name||requested.endsWith(`/${name}`)||strip(requested).endsWith(`/${name}`);
}
/** Deliver one authored screen, following route-alias stubs (shared screens) until a frame is rendered. */
export async function deliver_authored(driver:Driver,request:Extract<CoreEffect,{kind:"read_content"}>):Promise<readonly CoreEffect[]> {
 let read=request;
 for(let hop=0;hop<4;hop++){
  const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes:await authored_screen_bytes(read)});
  const next=effects.find(effect=>effect.kind==="read_content");
  if(!next||next.kind!=="read_content"||effects.some(effect=>effect.kind==="render"))return effects;
  read=next;
 }
 throw new Error(`Too many redirects from ${request.path}`);
}
/** Load the given bytes for a read request, then follow any route-alias redirect with authored screens. */
export async function deliver_bytes(driver:Driver,request:Extract<CoreEffect,{kind:"read_content"}>,bytes:Uint8Array):Promise<readonly CoreEffect[]> {
 const effects=driver.send({kind:"content_loaded",key:request.key,path:request.path,bytes});
 const next=effects.find(effect=>effect.kind==="read_content");
 if(!next||next.kind!=="read_content"||effects.some(effect=>effect.kind==="render"))return effects;
 return deliver_authored(driver,next);
}
/** Deliver one authored screen and its expected one-hop compatibility redirect. */
export async function load_authored_screen(driver:Driver,request:Extract<CoreEffect,{kind:"read_content"}>,expected_redirect:string) {
 const load=async (read:typeof request)=>driver.send({
  kind:"content_loaded",key:read.key,path:read.path,bytes:await authored_screen_bytes(read),
 });
 const effects=await load(request);
 const relocation=effects.find(effect=>effect.kind==="read_content");
 if(!relocation)return effects;
 if((relocation.path!==expected_redirect&&!(relocation.path.startsWith("shared/")&&expected_redirect.startsWith("shared/")))||relocation.interface_id!==request.interface_id)
  throw new Error(`Unexpected redirect from ${request.interface_id}/${request.path} to ${relocation.interface_id}/${relocation.path}`);
 return load(relocation);
}
/** Open an authored route through a controller-required package entry. */
export async function load_controller_screen(driver:Driver,interface_id:string,path:string,expected_redirect:string) {
 return load_authored_screen(driver,request_controller_screen(driver,interface_id,path),expected_redirect);
}
/** Open a home that requires a controller, like every family home, then request one screen from it. */
export function request_controller_screen(driver:Driver,interface_id:string,path:string):Extract<CoreEffect,{kind:"read_content"}> {
 const entry=driver.send({kind:"start",interface_id,entry_screen:"entry.yaml"})
  .find(effect=>effect.kind==="read_content");
 if(!entry)throw new Error("Missing controller interface entry request");
 const definition=screen("controller-entry",[],{extensions:{"smoothie:requires-controller":true}});
 driver.send({kind:"content_loaded",key:entry.key,path:entry.path,bytes:encode(JSON.stringify(definition))});
 const request=driver.send({kind:"navigate",target:path,mode:"push"}).find(effect=>effect.kind==="read_content");
 if(request?.kind!=="read_content")throw new Error("Missing authored controller screen request");
 return request;
}
/** Drive only public events with an explicit monotonic fake clock. */
export class Driver {
 readonly runtime:Runtime;now=0;
 constructor(overrides:Partial<RuntimeConfig>={}) {this.runtime=required(create_runtime(config(overrides)));}
 send(event:CoreEvent extends infer E?E extends CoreEvent?Omit<E,"now_ms">:never:never,elapsed=1):readonly CoreEffect[] {this.now+=elapsed;return required(this.runtime.dispatch({...event,now_ms:this.now} as CoreEvent));}
 load(definition:ScreenDefinition,path=`${definition.id}.yaml`):readonly CoreEffect[] {
  const effects=this.runtime.get_snapshot().stack_depth?this.send({kind:"navigate",target:path,mode:"push"}):this.send({kind:"start",interface_id:"fixture-revision",entry_screen:path});
  const read=effects.find(effect=>effect.kind==="read_content");if(!read||read.kind!=="read_content")throw new Error("Expected content read");return this.send({kind:"content_loaded",key:read.key,path:read.path,bytes:encode(JSON.stringify(definition))});
 }
}
