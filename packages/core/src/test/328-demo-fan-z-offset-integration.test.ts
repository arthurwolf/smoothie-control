// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

/** Adjustments on these demo screens must stay local. */
function local(effects: readonly CoreEffect[]): readonly CoreEffect[] {
 expect(effects.filter(effect => ["machine_request", "setting_write", "plugin_request"].includes(effect.kind))).toEqual([]);
 return effects;
}

/** Load the saved layout from a history entry. */
async function open_demo(driver: Driver, target: string): Promise<RenderFrame> {
 focus(driver, "open");
 const read = activate(driver).find(effect => effect.kind === "read_content");
 if (!read) throw new Error("Missing demo route " + target);
 expect(read.path).toBe(target);
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + read.path, import.meta.url)).bytes();
 return frame(local(driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes })));
}

/** Check focus before sending keyboard or button input. */
function focus(driver: Driver, node_id: string): void {
 local(driver.send({ kind: "input", event: { kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false } }));
 expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
}

/** Submit the focused control. Rejected edits can leave a draft without a new frame. */
function activate(driver: Driver): readonly CoreEffect[] {
 return local(driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } }));
}

/** Replace the exact field's unsubmitted text. */
function type_draft(driver: Driver, text: string): void {
 local(driver.send({ kind: "input", event: { kind: "text", edit_mode: "replace", text, source: "keyboard", timestamp: driver.now + 1, repeat: false } }));
}

it("preserves partial signed entry while nudging the last committed local Z offset", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 800, height: 480, shape: "rect" } });
 try {
  driver.load(screen("origin", [{ kind: "button", id: "open", text: "Offset", events: {
   activate: [{ kind: "navigate", target: "z-offset.yaml", mode: "push", arguments: { return_path: "history" } }],
  } }]));
  const initial = await open_demo(driver, "z-offset.yaml");
  const field = "local_z_offset_input";
  const nudge = "local_z_offset_nudge";
  const reading = (view: RenderFrame) => view.nodes.find(node => node.id === nudge + ".value_text")?.text;
  expect(reading(initial)).toBe("0.00 mm");
  focus(driver, field);
  type_draft(driver, "-");
  activate(driver);
  focus(driver, nudge + ".plus");
  const adjusted = frame(activate(driver));
  expect(reading(adjusted)).toBe("0.01 mm");
  expect(adjusted.nodes.find(node => node.id === field)?.text).toBe("-");
  focus(driver, field);
  type_draft(driver, "-1.99");
  expect(reading(frame(activate(driver)))).toBe("-1.99 mm");
  focus(driver, nudge + ".minus");
  const lower = frame(activate(driver));
  expect(reading(lower)).toBe("-2.00 mm");
  expect(lower.nodes.find(node => node.id === field)?.value).toBe(-2);
  expect(lower.nodes.find(node => node.id === nudge + ".minus")?.interaction.enabled).toBe(false);
  local(driver.send({ kind: "input", event: { kind: "back", source: "button", timestamp: driver.now + 1, repeat: false } }));
  expect(reading(await open_demo(driver, "z-offset.yaml"))).toBe("0.00 mm");
 } finally { driver.runtime.dispose(); }
});

it("shares an exact fan target with the slider while keeping zero distinct from the demo default", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 800, height: 480, shape: "rect" } });
 try {
  driver.load(screen("origin", [{ kind: "button", id: "open", text: "Fan", events: {
   activate: [{ kind: "navigate", target: "fan.yaml", mode: "push", arguments: { return_path: "history" } }],
  } }]));
  const initial = await open_demo(driver, "fan.yaml");
  const target = (view: RenderFrame) => view.nodes.find(node => node.id === "demo_adjust_fan_reading")?.text;
  expect(target(initial)).toBe("100 %");
  expect(initial.nodes.find(node => node.id === "standard-21.text")?.text).toContain("Default target");
  focus(driver, "standard-18");
  const off = frame(activate(driver));
  expect(target(off)).toBe("0 %");
  expect(off.nodes.find(node => node.id === "standard-21.text")?.text).toContain("Session target");
  const compact = frame(local(driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width: 240, height: 240, shape: "round" } })));
  expect(compact.nodes.find(node => node.id === "demo_adjust_fan")?.value).toBe(0);
  focus(driver, "demo_adjust_fan");
  type_draft(driver, "35");
  activate(driver);
  const restored = frame(local(driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width: 800, height: 480, shape: "rect" } })));
  expect(target(restored)).toBe("35 %");
 } finally { driver.runtime.dispose(); }
});
