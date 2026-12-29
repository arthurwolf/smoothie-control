// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const zero = {value: 0, unit: "mm", validity: "known", observed_at: 1000} as const;
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
 capabilities: {jog: true}, job: {state: "idle"}, alarms: [], temperatures: {}, outputs: {},
 configured_axes: {X: "radial", Z: "lift"},
 axes: {x: zero, z: zero, radial: zero, lift: zero},
 interface_profile: {
  source: "fixture", status: "ready", lathe: true, printer: false, cnc: false, plotter: false, laser: false,
  extruder: false, heated_bed: false, spindle: false, probe: false, fan: false, tool_count: 0, unmapped_count: 0,
  hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
  hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
 },
};

for (const family of ["cnc", "lathe", "universal", "universal-small", "universal-large", "laser", "printer"]) {
 it(`${family} motion distinguishes current zero from invalid mapped axes and ignores raw aliases`, async () => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: {...config().viewport, width: 720, height: 360, shape: "rect"}});
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const initial = frame(await deliver_authored(driver, request_controller_screen(driver, family, "motion.yaml")));
   expect(initial.nodes.some(node => node.id === "motion_z_control")).toBe(true);
   expect(initial.nodes.some(node => node.id === "motion_x_steps")).toBe(true);
   expect(initial.nodes.find(node => node.id === "motion_position_z")?.text).toBe("0 mm");

   /** Keep a valid raw x and z available to catch unintended fallback to either axis. */
   const update = (patch: Partial<MachineSnapshot>) => {
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, ...patch}});
    expect(effects.some(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toBe(false);
    return frame(effects).nodes;
   };
   for (const [lift, reason] of [
    [{...zero, validity: "stale"}, "Stale"],
    [{...zero, value: null}, "No reading"],
    [{...zero, unit: "degree"}, "Requires mm"],
   ] as const) {
    const nodes = update({axes: {...snapshot.axes, lift}});
    expect(nodes.some(node => node.id === "motion_z_control")).toBe(false);
    expect(nodes.find(node => node.id === "n14.value")?.text).toBe(reason);
    expect(nodes.some(node => node.id === "motion_x_steps")).toBe(true);
   }
   const partial = update({configured_axes: {Z: "lift"}});
   expect(partial.some(node => node.id === "motion_x_steps")).toBe(false);
   expect(partial.find(node => node.id === "motion_x_title")?.text).toBe("X · Not mapped");
   expect(partial.some(node => node.id === "motion_z_control")).toBe(true);
  } finally {
   driver.runtime.dispose();
  }
 });
}
