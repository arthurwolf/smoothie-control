// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type RenderFrame } from "@smoothie-control/contracts";
import { authored_screen_bytes, config, Driver, frame } from "./runtime_helpers";

/** Navigation in the plugin demo must never stop equipment, change settings, or launch a plugin. */
function navigation(effects: readonly CoreEffect[]): readonly CoreEffect[] {
 expect(effects.filter(effect => ["machine_request","setting_write","plugin_request"].includes(effect.kind))).toEqual([]);
 return effects;
}

/** Resolve shared device pages and the plugin's own files exactly as requested. */
async function load(driver: Driver, effects: readonly CoreEffect[]): Promise<RenderFrame> {
 const read = navigation(effects).find(effect => effect.kind === "read_content");
 if (!read) return frame(effects);
 const bytes = read.path.startsWith("shared/") ? await authored_screen_bytes(read) :
  await Bun.file(new URL("../../../../demos/plugin-hello/" + read.path, import.meta.url)).bytes();
 return frame(navigation(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes})));
}

/** Verify the focus destination before activation to avoid starting the demo plugin. */
async function press(driver: Driver, node_id: string): Promise<RenderFrame> {
 const focus = navigation(driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",timestamp:driver.now+1,repeat:false}}));
 expect(frame(focus).focus_id).toBe(node_id);
 return load(driver,driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));
}

for (const [width,height,shape] of [
 [800,480,"rect"], [240,240,"rect"], [256,144,"rect"], [240,240,"round"], [640,172,"rect"],
] as const) {
 it(`returns from Stop without sending commands on the ${width} × ${height} ${shape} plugin demo`, async () => {
  const driver = new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",capabilities:{target_pi:true},
   viewport:{...config().viewport,width,height,shape}});
  try {
   driver.send({kind:"host_root_changed",root:"settings",value:{interfaces:{count:0,entries:{}}}});
   await load(driver,driver.send({kind:"start",interface_id:"sd:plugin-hello",entry_screen:"home.yaml"}));
   for (const [id,name] of [["plugin_interfaces","interfaces"],["shared_interface_storage","storage"]] as const) {
    const origin = "shared/device-v1/responsive/" + name + ".yaml";
    await press(driver,id);
    expect(driver.runtime.get_snapshot().screen_path).toBe(origin);
    const stop = await press(driver,"shared_stop");
    expect(driver.runtime.get_snapshot().screen_path).toBe("stop.yaml");
    expect(stop.nodes.some(node => node.text === "No stop sent")).toBe(true);
    expect(stop.nodes.filter(node => node.kind === "button").map(node => node.id)).toEqual(["plugin_stop.action"]);
    await press(driver,"plugin_stop.action");
    expect(driver.runtime.get_snapshot().screen_path).toBe(origin);
   }
  } finally { driver.runtime.dispose(); }
 });
}

it("keeps the plugin interface picker hidden on non-Pi hosts", async () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,capabilities:{target_pi:false}});
 try {
  const home = await load(driver,driver.send({kind:"start",interface_id:"sd:plugin-hello",entry_screen:"home.yaml"}));
  expect(home.nodes.some(node => node.id === "plugin_interfaces")).toBe(false);
  expect(home.nodes.some(node => node.id === "start" && node.interaction.enabled)).toBe(true);
 } finally { driver.runtime.dispose(); }
});
