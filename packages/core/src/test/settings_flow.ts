// Ours
import { DEFAULT_LIMITS, failure, success, type CoreEffect, type CoreEvent, type JsonValue, type Result } from "@smoothie-control/contracts";
import { create_runtime } from "../index.ts";
import { config, encode, theme } from "./runtime_helpers.ts";

type JsonObject = {readonly [key:string]:JsonValue};
const fail = (message:string):Result<JsonValue> => failure("invalid_content",message);
/**
 * `settings_flow` conformance operation: drive the real runtime with a screen definition plus ordered steps
 * (`{activate:true}` or `{host_root,value,rejected?}`) and project host-visible effects and rendered texts.
 * Mirrors run_settings_flow in native/core/qualification/conformance.cpp; both must yield identical JSON.
 */
export function run_settings_flow(input:string):Result<JsonValue> {
 let scenario:JsonValue;
 try {scenario = JSON.parse(input) as JsonValue;} catch {return fail("Invalid settings_flow input");}
 if (scenario === null || typeof scenario !== "object" || Array.isArray(scenario)) return fail("Invalid settings_flow input");
 const object = scenario as JsonObject;
 const created = create_runtime(config({limits:DEFAULT_LIMITS,theme}));
 if (!created.ok) return created;
 const runtime = created.value;
 let now = 0;
 let texts:Record<string,JsonValue> = {};
 let unknown:JsonValue[] = [];
 const send = (event:CoreEvent extends infer E?E extends CoreEvent?Omit<E,"now_ms">:never:never):Result<readonly CoreEffect[]> => {now += 1;return runtime.dispatch({...event,now_ms:now} as CoreEvent);};
 const absorb = (effects:readonly CoreEffect[]):JsonValue[] => {
  const projected:JsonValue[] = [];
  for (const effect of effects) {
   if (effect.kind === "render") {
    texts = {};unknown = [];
    for (const node of effect.frame.nodes) {texts[node.id] = node.text ?? null;if (node.interaction.unknown) unknown.push(node.id);}
   } else if (effect.kind === "setting_write") projected.push({kind:"setting_write",key:effect.key,value:effect.value});
   else if (effect.kind === "diagnostic") projected.push({kind:"diagnostic",code:effect.error.code,message:effect.error.message});
  }
  return projected;
 };
 const started = send({kind:"start",package_revision:"flow-revision",entry_screen:"flow.yaml"});
 if (!started.ok) return started;
 const read = started.value.find(effect => effect.kind === "read_content");
 if (!read || read.kind !== "read_content") return fail("Expected content read");
 const loaded = send({kind:"content_loaded",key:read.key,path:read.path,bytes:encode(String(object.screen ?? ""))});
 if (!loaded.ok) return loaded;
 absorb(loaded.value);
 const steps = object.steps;
 if (!Array.isArray(steps)) return fail("Missing steps");
 const results:JsonValue[] = [];
 for (const step_value of steps) {
  if (step_value === null || typeof step_value !== "object" || Array.isArray(step_value)) return fail("Invalid step");
  const step = step_value as JsonObject;
  let result:Result<readonly CoreEffect[]>;
  if (step.activate !== undefined) result = send({kind:"input",event:{kind:"activate",source:"button",timestamp:now + 1,repeat:false}});
  else {
   const rejected = Array.isArray(step.rejected) ? step.rejected.map(entry => {const item = entry as JsonObject;return {key:String(item.key ?? ""),message:String(item.message ?? "")};}) : undefined;
   result = send({kind:"host_root_changed",root:String(step.host_root ?? "") as "settings",value:step.value ?? null,...(rejected?{rejected}:{})});
  }
  if (!result.ok) {results.push({error:result.error.code});continue;}
  results.push({effects:absorb(result.value),texts,unknown});
 }
 return success(results);
}
