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
 const render=effects.find(effect=>effect.kind==="render");if(!render||render.kind!=="render")throw new Error("Expected a rendered frame");return render.frame;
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
