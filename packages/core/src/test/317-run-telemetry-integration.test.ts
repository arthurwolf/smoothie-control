// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const panels = [
 [320, 240, "rect"], [360, 360, "round"], [240, 240, "round"], [256, 144, "rect"],
 [480, 200, "rect"], [640, 172, "rect"], [800, 480, "rect"],
] as const;
const workspaces = [[600, 400, "rect"], [800, 480, "rect"]] as const;
const speed = {value: 1200, unit: "rpm", validity: "known", observed_at: 1000} as const;

for (const process of ["cnc", "lathe"] as const) {
 for (const family of [process, "universal", "universal-small", "universal-large"]) {
  const cases = family === "universal-large" ? workspaces : panels;
  for (const [width, height, shape] of cases) it(`${family} run-${process} qualifies observations at ${width} × ${height}`, async () => {
   const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width, height, shape}});
   const shift = family === "universal-large" && width >= 700 ? 16 : height < 160 ? -1 : 0;
   const snapshot: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
    capabilities: {"job.pause": true}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
    job: {state: "running", path: "/sd/part.nc"}, spindle: {speed}, tool: {...speed, unit: "index", value: 0},
    interface_profile: {
     status: "ready", source: "fixture", tool_count: 1, unmapped_count: 0, printer: false,
     cnc: process === "cnc", lathe: process === "lathe", plotter: false, laser: false,
     extruder: false, heated_bed: false, spindle: true, probe: false, fan: false, hotend_output: "",
     bed_output: "", fan_output: "", spindle_output: "main", hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "rpm",
    },
   };
   /** No report may start a command or change the current file. */
   function observe(patch: Partial<MachineSnapshot>) {
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, ...patch, timestamp: driver.now + 1001}});
    expect(effects.filter(effect => ["machine_request", "diagnostic", "read_content"].includes(effect.kind))).toEqual([]);
    return frame(effects).nodes;
   }
   try {
    driver.send({kind: "machine_snapshot", snapshot});
    const loaded = await deliver_authored(driver, request_controller_screen(driver, family, `run-${process}.yaml`));
    const spindle = `n${67 + shift}.value_mono`;
    expect(frame(loaded).nodes.find(node => node.id === spindle)?.text).toBe("1200 rpm");
    if (process === "lathe") expect(frame(loaded).nodes.find(node => node.id === `n${70 + shift}.value_mono`)?.text).toBe("0");
    const wrong = observe({spindle: {speed: {...speed, unit: "normalized"}}});
    expect(wrong.find(node => node.id === spindle)?.text).toBe("Unit unknown");
    const stale = observe({spindle: {speed: {...speed, validity: "stale"}}});
    expect(stale.find(node => node.id === spindle)?.text).toBe("Stale");
    for (const withPath of [true, false]) {
     const id = `n${(withPath ? 63 : 40) + shift}`;
     for (const [value, unit, validity, expected, graphic] of [
      [0, "percent", "known", "0 %", true], [100, "percent", "known", "100 %", true],
      [32.5, "percent", "known", "32.5 %", true], [32, "percent", "stale", "Stale", false],
      [null, "percent", "known", "No reading", false], [30, "bytes", "known", "No reading", false],
      [-1, "percent", "known", "No reading", false], [101, "percent", "known", "No reading", false],
     ] as const) {
      const current = observe({job: {state: "running", ...(withPath ? {path: "/sd/part.nc"} : {}),
       percent: {value, unit, validity, observed_at: 1000}}});
      expect(current.find(node => node.id === id)?.text).toBe(expected);
      expect(current.some(node => node.id === id + "-progress")).toBe(graphic);
      if (shift === 16) expect(current.some(node => node.id === "n16-progress")).toBe(graphic);
     }
    }
    const paused = observe({job: {state: "paused", reported_name: "part.nc"}});
    expect(paused.some(node => node.text?.includes("Resume needs a file path"))).toBe(true);
    expect(paused.some(node => node.a11y.label === "Resume")).toBe(false);
    const unknown = observe({job: {state: "unknown"}, machine_state: "Idle"});
    expect(unknown.some(node => node.text === "No job running")).toBe(false);
    expect(unknown.some(node => node.text === "Job status unavailable")).toBe(true);
    const badTime = observe({job: {state: "running", elapsed_s: {...speed, unit: "second", value: -1},
     remaining_s: {...speed, unit: "minute", value: 90}}});
    expect(badTime.some(node => node.id === "job_countdown" || node.id === "rail_countdown")).toBe(false);
    expect(badTime.find(node => node.id === `n${46 + shift}`)?.text).toBe("No reading");
   } finally { driver.runtime.dispose(); }
  });
 }
}
