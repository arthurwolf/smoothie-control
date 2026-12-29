// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

/** Follow the original demo route through its alias without controller traffic. */
async function open_guide(driver: Driver, operation: string): Promise<RenderFrame> {
 let effects = driver.send({ kind: "navigate", target: operation + ".yaml", mode: "push" });
 for (const path of [operation + ".yaml", "filament-guide.yaml"]) {
  const read = effects.find(effect => effect.kind === "read_content");
  if (!read) throw new Error("Missing route to " + path);
  expect(read.path).toBe(path);
  const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + path, import.meta.url)).bytes();
  effects = driver.send({ kind: "content_loaded", path, key: read.key, bytes });
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
 }
 return frame(effects);
}

/** Exercise the physical-button path, including offscreen focus reveal. */
function input(driver: Driver, event: "activate" | "back"): readonly CoreEffect[] {
 const effects = driver.send({ kind: "input", event: { kind: event, source: "button", timestamp: driver.now + 1, repeat: false } });
 expect(effects.some(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toBe(false);
 return effects;
}

for (const [width, height, shape] of [[256,144,"rect"], [640,172,"rect"], [240,240,"round"], [360,360,"round"], [800,480,"rect"]] as const) {
 it(`keeps a paused job intact through simulated load and unload at ${width} × ${height}`, async () => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width, height, shape } });
  try {
   driver.load(screen("origin", [{ kind: "text", id: "session_state", text: "", bindings: {
    text: 'concat(session.demo_print, "/", session.filename, "/", text(session.progress), "/", session.status, "/", session.filament)',
   } }], { session_defaults: { demo_print: "paused", filename: "Bracket.gcode", progress: 0, status: "Paused", filament: "Unknown" } }));
   const blocked = await open_guide(driver, "unload");
   expect(blocked.nodes.find(node => node.id === "filament_unload_confirmation")?.interaction.enabled).toBe(false);
   expect(blocked.nodes.some(node => node.text === "Filament unknown · load first" && node.clip.height > 0)).toBe(true);
   input(driver, "back");
   for (const [operation, state] of [["load", "Loaded"], ["unload", "Unloaded"]] as const) {
    const guide = await open_guide(driver, operation);
    const node_id = "filament_" + operation + "_confirmation";
    expect(guide.nodes.find(node => node.id === node_id)?.interaction.enabled).toBe(true);
    const focus = driver.send({ kind: "input", event: { kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false } });
    expect(frame(focus).focus_id).toBe(node_id);
    expect(frame(focus).nodes.find(node => node.id === node_id)?.clip.height).toBeGreaterThan(0);
    const done = frame(input(driver, "activate"));
    expect(done.nodes.find(node => node.id === node_id)?.interaction.enabled).toBe(false);
    expect(done.nodes.some(node => node.text?.includes("load first"))).toBe(false);
    const returned = frame(input(driver, "back"));
    expect(returned.nodes.find(node => node.id === "session_state")?.text).toBe("paused/Bracket.gcode/0/Paused/" + state);
   }
  } finally { driver.runtime.dispose(); }
 });
}
