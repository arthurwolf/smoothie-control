// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, request_controller_screen } from "./runtime_helpers";

const compact = [320, 240, "rect"] as const;
const common = [compact, [360, 360, "round"], [172, 640, "rect"], [256, 144, "rect"], [640, 172, "rect"]] as const;
const fan_panels = [...common, [240, 240, "round"]] as const;
const plotter_panels = [...common, [480, 200, "rect"], [480, 320, "rect"]] as const;
const workspaces = [[600, 400, "rect"], [1024, 600, "rect"]] as const;
const aliases = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa", "smoothie-glcd", "universal"];

/** Match the public alert and its message separately, including the absence of a dismissal control. */
function expect_warning(view: RenderFrame, id: string, message: string | null): void {
 const alerts = view.nodes.filter(n => n.id === id);
 expect(alerts).toHaveLength(message === null ? 0 : 1);
 if (message !== null) expect(alerts[0]?.a11y.role).toBe("alert");
 expect(view.nodes.find(n => n.id === id + ".message")?.text).toBe(message ?? undefined);
 expect(view.nodes.some(n => n.id === id + ".close")).toBe(false);
}

for (const path of ["fan.yaml", "run-plotter.yaml"] as const) {
 const fan = path === "fan.yaml";
 const families = fan ? [...aliases, "universal-small", "universal-large"]
  : ["plotter", "universal", "universal-small", "universal-large"];
 for (const family of families) {
  // Marlin exercises every shared fan layout. Each other alias still opens via its own package.
  const panels = family === "universal-large" ? workspaces : !fan ? plotter_panels
   : family === "marlin" || family === "universal-small" ? fan_panels : [compact];
  for (const [width, height, shape] of panels) it(`${family} loads and updates the ${path} warning at ${width} × ${height}`, async () => {
   const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport: {
    ...config().viewport, width, height, shape, orientation: width < height ? "portrait" : "landscape",
   }});
   const snapshot: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: fan ? "Idle" : "Run", timestamp: 1000,
    axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: fan ? "idle" : "running"},
    capabilities: fan ? {set_output: false} : {"job.pause": false},
    interface_profile: {
     status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0,
     printer: fan, plotter: !fan, cnc: false, laser: false, lathe: false,
     extruder: false, heated_bed: false, spindle: false, probe: false, fan,
     hotend_output: "", bed_output: "", spindle_output: "", fan_output: fan ? "cooling" : "",
     hotend_unit: "", bed_unit: "", spindle_unit: "", fan_unit: fan ? "pwm" : "",
    },
   };
   /** Host updates must not navigate or send commands. */
   function observe(changes: Partial<MachineSnapshot>): RenderFrame {
    const effects = driver.send({kind: "machine_snapshot", snapshot: {
     ...snapshot, ...changes, timestamp: 1001 + driver.now,
    }});
    expect(effects.filter(e => ["read_content", "diagnostic", "machine_request", "setting_write"].includes(e.kind))).toEqual([]);
    return frame(effects);
   }
   try {
    driver.send({kind: "machine_snapshot", snapshot});
    const loaded = await deliver_authored(driver, request_controller_screen(driver, family, path));
    expect(loaded.filter(e => e.kind === "diagnostic" || e.kind === "machine_request")).toEqual([]);
    if (fan) {
     expect_warning(frame(loaded), "locked-set-output", "Output control unavailable");
     expect_warning(observe({capabilities: {set_output: true}}), "locked-set-output", null);
     expect_warning(observe({capabilities: {}}), "locked-set-output", "Output control not reported");
    } else {
     expect_warning(frame(loaded), "locked-job-pause", "Pause not permitted");
     expect_warning(observe({capabilities: {"job.pause": true}}), "locked-job-pause", null);
     expect_warning(observe({job: {state: "paused"}}), "locked-job-pause", "Resume needs a reported file");
    }
   } finally {
    driver.runtime.dispose();
   }
  });
 }
}
