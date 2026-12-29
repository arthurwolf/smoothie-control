// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const routes = [
 ["cnc", "cnc", "n7", "Milling preparation", "milling-preflight.yaml"],
 ["laser", "laser", "n7", "Laser preparation", "laser-preflight.yaml"],
 ["lathe", "lathe", "n7", "Turning preparation", "turning-preflight.yaml"],
 ["plotter", "plotter", "n7", "Drawing preparation", "drawing-preflight.yaml"],
 ["printer", "printer", "n7", "Print preparation", "print-preflight.yaml"],
 ["prusa", "printer", "n7", "Print preparation", "print-preflight.yaml"],
 ["marlin", "printer", "n7", "Print preparation", "print-preflight.yaml"],
 ["smoothie-glcd", "printer", "n7", "Print preparation", "print-preflight.yaml"],
 ["universal", "laser", "n13", "Laser preparation", "laser-preflight.yaml"],
 ["universal-small", "plotter", "n16", "Drawing preparation", "drawing-preflight.yaml"],
 ["universal-large", "lathe", "n35", "Turning preparation", "turning-preflight.yaml"],
] as const;

it.each(routes)("%s Prepare reports profile state and opens the named task", async (family, process, id, label, target) => {
 const large = family === "universal-large";
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: { ...config().viewport, width: large ? 1024 : 480, height: large ? 600 : 320, shape: "rect" } });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, alarms: [], temperatures: {}, job: { state: "idle" },
 };
 let timestamp = snapshot.timestamp;
 /** Simulate a profile update without invoking discovery. */
 function report(status: "loading" | "error" | "ready"): ReturnType<typeof frame> {
  const effects = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: ++timestamp, interface_profile: {
    status, source: "fixture", tool_count: 0, unmapped_count: 0,
    printer: process === "printer", cnc: process === "cnc", laser: process === "laser",
    plotter: process === "plotter", lathe: process === "lathe",
    extruder: false, heated_bed: false, spindle: false, probe: false, fan: false,
    hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
    hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
   },
  } });
  expect(effects.some(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toBe(false);
  return frame(effects);
 }
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const opening = await load_controller_screen(driver, family, "prepare.yaml", "shared/machine-v1/common/prepare.yaml");
  const initial = frame(opening);
  if (family.startsWith("universal")) {
   expect(initial.nodes.find(node => node.id === (large ? "n38" : "n22"))?.text).toBe("Preparation library");
  }
  for (const [view, message] of [[initial, "Machine type not detected"], [report("loading"), "Reading configuration…"],
   [report("error"), "Cannot read configuration"]] as const) {
   expect(view.nodes.find(node => node.id === "prepare-machine-unknown.message")?.text).toBe(message);
   expect(view.nodes.find(node => node.id === "prepare-detect")?.clip.height).toBeGreaterThan(0);
  }
  const ready = report("ready");
  expect(ready.nodes.some(node => node.id === "prepare-detect" || node.id === "prepare-machine-unknown.message")).toBe(false);
  expect(ready.nodes.find(node => node.id === id)?.text).toBe(label);
  driver.send({ kind: "input", event: { kind: "focus", node_id: id, source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(driver.runtime.get_snapshot().focus_id).toBe(id);
  const effects = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(effects.find(effect => effect.kind === "read_content")?.path).toBe(target);
 } finally {
  driver.runtime.dispose();
 }
});
