// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

/** Reject controller traffic and follow demo aliases through the saved screen files. */
async function arrive(driver: Driver, effects: readonly CoreEffect[]): Promise<RenderFrame> {
 for (let hop = 0; hop < 3; hop++) {
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const read = effects.find(effect => effect.kind === "read_content");
  if (!read) return frame(effects);
  const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + read.path, import.meta.url)).bytes();
  effects = driver.send({ kind: "content_loaded", path: read.path, key: read.key, bytes });
 }
 throw new Error("Unexpected demo motion redirect");
}

/** Activate a local control only after the requested focus is confirmed. */
function press(driver: Driver, node_id: string): RenderFrame {
 const focus = driver.send({ kind: "input", event: { kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false } });
 expect(frame(focus).focus_id).toBe(node_id);
 const effects = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 expect([...focus, ...effects].some(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toBe(false);
 return frame(effects);
}

it.each([["x", "standard-24"], ["y", "standard-25"], ["z", "standard-26"]] as const)(
 "keeps the %s jog alias, exact editor and short target label on the same simulated axis", async (axis, plus) => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: { ...config().viewport, width: 800, height: 480, shape: "rect" } });
  const name = axis.toUpperCase();
  const position = (view: RenderFrame) => view.nodes.find(node => node.id === "binding-b575f4cb13f8ef72")?.text;
  try {
   driver.load(screen("origin", []));
   const initial = await arrive(driver, driver.send({ kind: "navigate", target: "move-" + axis + ".yaml", mode: "push" }));
   expect(position(initial)).toBe(name + " unset");
   expect(initial.nodes.find(node => node.id === plus)?.a11y.label).toBe(name + " +0.1 mm");
   expect(position(press(driver, plus))).toBe(name + " 0.10 mm");
   const precise = press(driver, "standard-48");
   expect(precise.nodes.filter(node => node.id.startsWith("demo_exact_")).map(node => node.id)).toEqual(["demo_exact_" + axis]);
   const short = frame(driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width: 256, height: 144, shape: "rect" } }));
   expect(short.nodes.find(node => node.id === "demo_axis_target_label.text")?.text).toBe("Target " + name + " (mm)");
   const editor = short.nodes.find(node => node.id === "demo_exact_" + axis);
   expect(editor?.clip.height).toBeGreaterThan(0);
   expect(editor?.clip.height).toBe(editor?.bounds.height);
  } finally { driver.runtime.dispose(); }
 });

it("reports a simulated X reference as zero without inventing Y or Z positions", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: { ...config().viewport, width: 800, height: 480, shape: "rect" } });
 try {
  driver.load(screen("origin", []));
  const homing = await arrive(driver, driver.send({ kind: "navigate", target: "homing.yaml", mode: "push" }));
  expect(homing.nodes.some(node => node.id === "reference_single_axes")).toBe(true);
  expect(press(driver, "standard-17").nodes.find(node => node.id === "binding-2c5df1a3abd6f681")?.text).toBe("Last simulated reference · X");
  const move = await arrive(driver, driver.send({ kind: "navigate", target: "move.yaml", mode: "push" }));
  expect(move.nodes.find(node => node.id === "binding-9a75a48bb4fca866")?.text).toBe("X 0.00 mm  Y unset");
  expect(move.nodes.find(node => node.id === "binding-cd46b236a81d617d")?.text).toBe("Z unset");
  const map = await arrive(driver, driver.send({ kind: "navigate", target: "absolute-move.yaml", mode: "push" }));
  expect(map.nodes.find(node => node.id === "binding-481072b0547e16e0")?.text).toBe("X 0.0 mm · Y unset");
 } finally { driver.runtime.dispose(); }
});
