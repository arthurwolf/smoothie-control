// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "lathe", "printer", "plotter", "marlin", "prusa", "smoothie-glcd",
 "universal", "universal-small", "universal-large"];
const panels = [
 [320, 240, "rect"], [360, 360, "round"], [240, 240, "round"], [256, 144, "rect"],
 [480, 200, "rect"], [640, 172, "rect"], [800, 480, "rect"],
] as const;
const workspaces = [[600, 400, "rect"], [800, 480, "rect"]] as const;
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
 capabilities: {"job.pause": true, "job.resume": true}, axes: {}, outputs: {}, temperatures: {},
 alarms: [], job: {state: "unknown"},
};

for (const family of families) {
 // Marlin covers every shared root. Exercise the other two aliases at the normal entry size.
 const sizes = family === "universal-large" ? workspaces : family === "universal-small" ? panels.slice(0, 6)
  : ["prusa", "smoothie-glcd"].includes(family) ? panels.slice(0, 1) : panels;
 for (const [width, height, shape] of sizes) it(`${family} qualifies job data at ${width} × ${height}`, async () => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width, height, shape}});
  const rail = family === "universal-large" && width >= 700;
  const offset = rail ? 16 : height < 160 ? -1 : 0;
  const progress = (family.startsWith("universal") ? 70 : 66) + offset;
  /** Report only synthetic observations. None may dispatch a request. */
  function observe(job: MachineSnapshot["job"], machine_state = "Run") {
   const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, job, machine_state, timestamp: driver.now + 1001}});
   expect(effects.filter(effect => ["machine_request", "setting_write", "read_content", "diagnostic"].includes(effect.kind))).toEqual([]);
   return frame(effects).nodes;
  }
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const opened = await deliver_authored(driver, request_controller_screen(driver, family, "job.yaml"));
   const unknown = frame(opened).nodes;
   expect(unknown.find(node => node.id === `n${9 + offset}`)?.text).toBe("Job status unavailable");
   expect(unknown.find(node => node.id === `n${11 + offset}`)?.interaction.enabled).toBe(true);
   const idle = observe({state: "idle"}, "Idle");
   expect(idle.find(node => node.id === `n${9 + offset}`)?.text).toBe("No job running");
   expect(idle.find(node => node.id === `n${11 + offset}`)?.interaction.enabled).toBe(true);
   const paused = observe({state: "paused", reported_name: "reported.nc"}, "Idle");
   expect(paused.find(node => node.id === "locked-job-pause")?.text).toBe("Resume needs a reported file");
   expect(paused.find(node => node.id === `n${58 + offset}`)?.interaction.enabled).toBe(false);
   for (const [value, unit, validity, expected, graphic] of [
    [0, "percent", "known", "0 %", true], [100, "percent", "known", "100 %", true],
    [32.5, "percent", "known", "32.5 %", true], [32, "percent", "stale", "Stale", false],
    [null, "percent", "known", "No reading", false], [30, "bytes", "known", "No reading", false],
    [-1, "percent", "known", "No reading", false], [101, "percent", "known", "No reading", false],
   ] as const) {
    const current = observe({state: "running", path: "/sd/part.nc", percent: {value, unit, validity, observed_at: 1000}});
    expect(current.find(node => node.id === `n${progress}`)?.text).toBe(expected);
    expect(current.some(node => node.id === `n${progress}-progress`)).toBe(graphic);
    if (rail) expect(current.some(node => node.id === "n16-progress")).toBe(graphic);
    expect(current.find(node => node.id === "operator_pause")?.interaction.enabled).toBe(true);
   }
   const seconds = {value: 90, unit: "second", validity: "known", observed_at: 1000} as const;
   const badTime = observe({state: "running", elapsed_s: {...seconds, value: -1}, remaining_s: {...seconds, unit: "minute"}});
   expect(badTime.some(node => node.id === "job_countdown" || node.id === "rail_countdown")).toBe(false);
   expect(badTime.find(node => node.id === `n${progress + 6}`)?.text).toBe("No reading");
   const staleTime = observe({state: "running", elapsed_s: seconds, remaining_s: {...seconds, validity: "stale"}});
   expect(staleTime.find(node => node.id === `n${progress + 6}`)?.text).toBe("Stale");
  } finally { driver.runtime.dispose(); }
 });
}
