// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type RenderFrame } from "../../../packages/contracts/src/index.ts";
import { config, Driver, frame, screen } from "../../../packages/core/src/test/runtime_helpers.ts";

/** Drive demo-only input and screen loads, rejecting delivery outside the session. */
function local(effects: readonly CoreEffect[]): readonly CoreEffect[] {
 expect(effects.filter(effect => ["machine_request","setting_write","plugin_request"].includes(effect.kind))).toEqual([]);
 return effects;
}

/** Load the saved screen, preserving the arguments supplied by the actual route. */
async function arrive(driver: Driver, effects: readonly CoreEffect[]): Promise<RenderFrame> {
 const read = local(effects).find(effect => effect.kind === "read_content");
 if (!read) return frame(effects);
 const bytes = await Bun.file(new URL(read.path==="mesh.yaml"?"./M194-mesh-compact-grid-isolated-candidate-v2.yaml":"../../../demos/3d-printer/" + read.path, import.meta.url)).bytes();
 return frame(local(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes})));
}

/** Reject an ignored focus request before activating a different control. */
function press(driver: Driver, node_id: string): readonly CoreEffect[] {
 const focus = local(driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",timestamp:driver.now+1,repeat:false}}));
 expect(frame(focus).focus_id).toBe(node_id);
 return local(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));
}

const standard = ["standard-19","standard-18","standard-16","standard-17","standard-17","standard-20"] as const;
const wide = ["wide-30","wide-29","wide-27","wide-28","wide-28","wide-31"] as const;
const compact = ["compact-16","compact-17","compact-19","compact-20","compact-16","compact-22"] as const;
const small = ["compact-18","compact-17","compact-15","compact-16","compact-16","compact-19"] as const;

for (const [width,height,shape,ids] of [
 [800,480,"rect",standard], [1100,420,"rect",wide], [1800,600,"rect",wide],
 [1800,900,"rect",wide], [3000,1200,"rect",wide], [640,480,"rect",compact],
 [300,240,"rect",compact], [360,360,"round",compact], [640,172,"rect",small], [240,240,"round",small],
] as const) {
 const viewport = {...config().viewport,width,height,shape};
 for (const corner of [undefined, "front left"]) {
  it(`rejects ${corner ?? "missing corner"} at ${width} × ${height} and returns to the corner list`, async () => {
   const driver = new Driver({registry:COMPONENT_REGISTRY,viewport});
   try {
    driver.load(screen("origin", [], {session_defaults:corner ? {corner} : {}}));
    const point = await arrive(driver,driver.send({kind:"navigate",target:"level-point.yaml",mode:"push"}));
    expect(point.nodes.some(node => node.text === "No corner selected")).toBe(true);
    expect(point.nodes.some(node => node.id === "leveling_confirmation")).toBe(false);
    const menu = await arrive(driver,press(driver,"missing_corner.action"));
    expect(driver.runtime.get_snapshot().screen_path).toBe("leveling.yaml");
    expect(menu.nodes.some(node => node.text?.startsWith("0/4 "))).toBe(true);
   } finally { driver.runtime.dispose(); }
  });
 }

 it(`keeps each checked corner and unlocks mesh acceptance at ${width} × ${height}`, async () => {
  const driver = new Driver({registry:COMPONENT_REGISTRY,viewport});
  try {
   driver.load(screen("origin"));
   let menu = await arrive(driver,driver.send({kind:"navigate",target:"leveling.yaml",mode:"push"}));
   const [rear_left,rear_right,front_left,front_right,next,mesh] = ids;
   const corners = [[rear_left,"Rear left"], [rear_right,"Rear right"], [front_left,"Front left"], [front_right,"Front right"]] as const;
   for (const [index,[id,corner]] of corners.entries()) {
    expect(menu.nodes.some(node => node.text?.startsWith(index + "/4 "))).toBe(true);
    const point = await arrive(driver,press(driver,id));
    expect(driver.runtime.get_snapshot().screen_path).toBe("level-point.yaml");
    expect(point.nodes.some(node => node.text === corner)).toBe(true);
    expect(point.nodes.some(node => node.text === "Not checked")).toBe(true);
    const checked = frame(press(driver,"leveling_confirmation"));
    expect(checked.nodes.some(node => node.text === "Checked")).toBe(true);
    expect(checked.nodes.find(node => node.id === "leveling_confirmation")?.interaction.enabled).toBe(false);
    menu = await arrive(driver,press(driver,next));
    expect(menu.nodes.find(node => node.id === id)?.text).toBe(corner + " ✓");
   }
   expect(menu.nodes.some(node => node.text?.startsWith("4/4 "))).toBe(true);
   const revisited = await arrive(driver,press(driver,rear_left));
   expect(revisited.nodes.find(node => node.id === "leveling_confirmation")?.interaction.enabled).toBe(false);
   await arrive(driver,press(driver,next));
   const ready = await arrive(driver,press(driver,mesh));
   expect(driver.runtime.get_snapshot().screen_path).toBe("mesh.yaml");
   expect(ready.nodes.find(node => node.id === "leveling_confirmation")?.interaction.enabled).toBe(true);
   const focus = frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:"leveling_confirmation",source:"button",timestamp:driver.now+1,repeat:false}})));
   const focused = focus.nodes.find(node=>node.id==="leveling_confirmation");
   expect(focused?.bounds).toEqual(focused?.clip);
   expect(focus.focus_id).toBe("leveling_confirmation");
   const accepted = frame(press(driver,"leveling_confirmation"));
   expect(accepted.nodes.find(node=>node.id==="leveling_confirmation")?.interaction.enabled).toBe(false);
   expect(accepted.nodes.find(node=>node.id==="leveling_confirmation")?.text?.includes("accepted") || accepted.nodes.find(node=>node.id==="leveling_confirmation")?.text==="Accepted").toBe(true);

  } finally { driver.runtime.dispose(); }
 });
}
