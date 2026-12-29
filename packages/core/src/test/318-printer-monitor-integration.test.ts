// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const families = ["printer", "universal", "universal-small", "universal-large", "marlin", "prusa", "smoothie-glcd"];
const reading = { value: 0, unit: "percent", observed_at: 1000, validity: "known" } as const;
const cases = [
 [reading, "0 %", true],
 [{ ...reading, value: 32.5 }, "32.5 %", true],
 [{ ...reading, value: 100 }, "100 %", true],
 [{ ...reading, value: null }, "No reading", false],
 [{ ...reading, value: -1 }, "No reading", false],
 [{ ...reading, value: 101 }, "No reading", false],
 [{ ...reading, unit: "second" }, "No reading", false],
 [{ ...reading, validity: "stale" }, "Stale", false],
 [undefined, "No reading", false],
] as const;

it.each(families)("%s printer monitor keeps progress and reported state consistent with or without a file", async family => {
 const large = family === "universal-large";
 const width = family === "universal-small" ? 320 : 800;
 const driver = new Driver({ registry: COMPONENT_REGISTRY,
  viewport: { ...config().viewport, width, height: width === 320 ? 320 : 480, shape: "rect" } });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: { "job.pause": true }, axes: {}, outputs: {}, temperatures: {}, alarms: [],
  job: { state: "running" },
  interface_profile: {
   status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0,
   printer: true, cnc: false, laser: false, plotter: false, lathe: false,
   extruder: false, heated_bed: false, spindle: false, probe: false, fan: false,
   hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
   hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
  },
 };
 let timestamp = snapshot.timestamp;
 /** Report one controller update without issuing an operator command. */
 function update(job: NonNullable<MachineSnapshot["job"]>): ReturnType<typeof frame> {
  const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: ++timestamp, job } });
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  return frame(effects);
 }
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  await load_controller_screen(driver, family, "run-printer.yaml", "shared/machine-v1/printing/playback.yaml");
  for (const path of ["/sd/fixture.gcode", undefined]) {
   const label = large ? (path ? "n79" : "n56") : (path ? "n63" : "n40");
   for (const [percent, expected, show_bar] of cases) {
    const { nodes } = update({ state: "running", path, percent });
    expect(nodes.find(node => node.id === label)?.text).toBe(expected);
    expect(nodes.some(node => node.id === label + "-progress")).toBe(show_bar);
    if (large) {
     expect(nodes.find(node => node.id === "n16")?.text).toBe(expected.replace(" %", "%"));
     expect(nodes.some(node => node.id === "n16-progress")).toBe(show_bar);
    }
   }
  }
  for (const [state, expected] of [["starting", "Starting"], ["suspended", "Suspended"], ["cancelling", "Cancelling"]] as const) {
   const { nodes } = update({ state });
   expect(nodes.find(node => node.id === (large ? "n23" : "n7"))?.text).toBe(expected);
  }
 } finally {
  driver.runtime.dispose();
 }
});
