// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small"];

it.each(families)("%s keeps Exact distance selected through touch, focus and a layout change", async family => {
 const small = family === "universal-small";
 const viewport = { ...config().viewport, width: small ? 360 : 800, height: small ? 360 : 480,
  shape: small ? "round" as const : "rect" as const };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: { state: "idle" },
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  let view = frame(await load_controller_screen(driver, family, "preferences.yaml", "shared/machine-v1/preferences.yaml"));
  expect(view.nodes.some(n => n.id === "preset_distance.highlight.1")).toBe(true);
  for (const [index, distance] of ["0.01", "0.1", "1", "10"].entries()) {
   const node_id = "preset_distance.button." + index;
   const button = view.nodes.find(n => n.id === node_id);
   if (!button) throw Error("Missing " + node_id);
   const x = button.bounds.x + button.bounds.width / 2;
   const y = button.bounds.y + button.bounds.height / 2;
   const effects = index % 2 === 0
    ? (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
     kind: "input", event: { kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false },
    }))
    : (["focus", "activate"] as const).flatMap(kind => driver.send({
     kind: "input", event: { kind, node_id, source: "button", timestamp: driver.now + 1, repeat: false },
    }));
   expect(effects.some(e => e.kind === "machine_request")).toBe(false);
   view = frame(effects.slice().reverse());
   expect(view.nodes.some(n => n.text === distance + " mm")).toBe(true);
   expect(view.nodes.filter(n => n.id.startsWith("preset_distance.highlight.")).map(n => n.id))
    .toEqual(["preset_distance.highlight." + index]);
   if (index % 2) expect(view.focus_id).toBe(node_id);
  }
  const narrow = frame(driver.send({ kind: "viewport_changed", viewport: { ...viewport,
   width: family === "universal-large" ? 640 : 240, height: small ? 240 : 480 } }));
  expect(narrow.nodes.some(n => n.text === "10" || n.text === "10 mm")).toBe(true);
  const restored = frame(driver.send({ kind: "viewport_changed", viewport }));
  expect(restored.nodes.some(n => n.id === "preset_distance.highlight.3")).toBe(true);
  expect(restored.nodes.some(n => n.text === "10 mm")).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});
