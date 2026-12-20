import {describe,it,expect} from "bun:test";
import {render_nodes} from "./components_helpers.ts";
import {frame} from "./runtime_helpers.ts";

const authored = async (path: string, id: string) => {
 const source = await Bun.file(new URL("../../../../" + path, import.meta.url)).text();
 const document = Bun.YAML.parse(source) as {root: unknown, variants?: {root: unknown}[]};
 function find(value: unknown): Record<string, unknown> | undefined {
  if (!value || typeof value !== "object") return;
  const node = value as Record<string, unknown>;
  if (node.id === id && node.kind === "slider") return node;
  for (const child of Object.values(node)) {
   const result = find(child);
   if (result) return result;
  }
 }
 const slider = find(document);
 if (!slider) throw Error("Missing range " + id + " in " + path);
 return slider;
};

describe("Operator adjustment controls", () => {
 for (const [path, id, key, expected] of [
  ["demos/3d-printer/fan.yaml","demo_adjust_fan","session.fan",50],
  ["demos/3d-printer/speed-flow.yaml","range_demo_adjust_speed","session.speed",155],
  ["demos/3d-printer/speed-flow.yaml","range_demo_adjust_flow","session.flow",100],
  ["examples/interface-sets/universal/override-adjust.yaml","range_operator_feed_percent","session.operator_feed_percent",100],
  ["examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml","range_operator_fan_value","session.operator_fan_value",50],
  ["examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml","range_operator_spindle_normalized_value","session.operator_spindle_normalized_value",0.5],
  ["examples/shared-screens/device-v1/responsive/display-settings.yaml","brightness","settings.display.brightness",55],
  ["examples/shared-screens/gestures-v1/brightness.yaml","brightness_value","settings.display.brightness",55],
 ] as const) {
  it("should update " + key + " without issuing machine requests when dragging " + id, async () => {
   const slider = await authored(path,id);
   // Exercise the selected control without the surrounding profile and route guards.
   delete slider.visible_when;
   const result = render_nodes([slider,{kind:"text",id:"reading",text:"",bindings:{text:"text("+key+" ?? -1)"}}]);
   const bounds = result.frame.nodes.find(n=>n.id===id)!.bounds;
   const pointer = (kind:"pointer_down"|"pointer_move"|"pointer_up",fraction:number) => {
    const effects=result.driver.send({kind:"input",event:{kind,id:1,source:"pointer",timestamp:result.driver.now+1,repeat:false,
     x:bounds.x+bounds.width*fraction,y:bounds.y+bounds.height*0.7}});
    expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
    const writes=effects.filter(effect=>effect.kind==="setting_write");
    expect(writes.length).toBe(kind==="pointer_up" && key.startsWith("settings.") ? 1 : 0);
    return effects;
   };
   pointer("pointer_down",0.2);
   pointer("pointer_move",0.5);
   const released = frame(pointer("pointer_up",0.5));
   expect(Number(released.nodes.find(node=>node.id==="reading")?.text)).toBe(expected);
  });
 }
});
