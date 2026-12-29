// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineInterfaceProfile, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const profile: MachineInterfaceProfile = {
 status: "ready", source: "fixture", printer: true, cnc: false, laser: false, plotter: false,
 lathe: false, extruder: true, heated_bed: false, spindle: false, probe: false, fan: false,
 hotend_output: "nozzle", bed_output: "", fan_output: "", spindle_output: "", hotend_unit: "celsius",
 bed_unit: "", fan_unit: "", spindle_unit: "", tool_count: 1, unmapped_count: 0,
};
const ready: MachineSnapshot = {
 session_id: 1, timestamp: 1, connection_state: "connected", machine_state: "Idle", job: { state: "idle" },
 interface_profile: profile, axes: {}, outputs: {}, alarms: [],
 capabilities: { jog: true, "jog.extruder": true, "jog.extruder.verified": true, "jog.extruder.ready": true },
 temperatures: { nozzle: { value: 204.5, unit: "celsius", validity: "known", observed_at: 1 } },
 targets: { nozzle: { value: 205, unit: "celsius", validity: "known", observed_at: 1 } },
};
const steps = [
 ["filament_load_1", 1], ["filament_unload_1", -1], ["filament_load_5", 5], ["filament_unload_5", -5],
] as const;
const playbackIdle = { ...ready.capabilities, "jog.extruder.idle": true };
const blocked: Partial<MachineSnapshot>[] = [
 { interface_profile: { ...profile, tool_count: 0 } }, { interface_profile: { ...profile, tool_count: 2 } },
 { interface_profile: { ...profile, status: "loading" } }, { interface_profile: { ...profile, extruder: false } },
 { interface_profile: { ...profile, hotend_output: "" } }, { machine_state: "Run" }, { machine_state: "Unknown" },
 { timestamp: 0 }, { job: { state: "unknown", path: "/sd/job.gcode" }, capabilities: playbackIdle },
 ...["running", "starting", "pause_requested", "resume_requested", "cancelling", "suspended", "paused", "failed", "unknown"]
  .map(state => ({ job: { state } })),
 ...["jog", "jog.extruder", "jog.extruder.verified", "jog.extruder.ready"]
  .map(key => ({ capabilities: { ...ready.capabilities, [key]: false } })),
];

const panels = [
 [320, 240, "rect"],
 [320, 320, "rect"], [480, 200, "rect"], [800, 480, "rect"], [360, 360, "round"],
 [240, 240, "round"], [172, 640, "rect"], [256, 144, "rect"], [640, 172, "rect"],
] as const;
const large_panels = [[640, 480, "rect"], [1024, 600, "rect"]] as const;

for (const family of ["printer", "marlin", "prusa", "smoothie-glcd", "universal", "universal-small"]) {
 for (const [width, height, shape] of [[320,240,"rect"], [360,360,"round"]] as const) {
  it(`${family} keeps both temperatures and the first pair of filament actions visible at ${width} × ${height}`, async () => {
   const driver = new Driver({registry: COMPONENT_REGISTRY, controls:"two_button",
    viewport:{...config().viewport, width, height, shape}});
   try {
    driver.send({kind:"machine_snapshot", snapshot:ready});
    const request = request_controller_screen(driver, family, "filament.yaml");
    const opened = await deliver_authored(driver, request);
    expect(opened.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
    const nodes = frame(opened).nodes;
    expect(nodes.some(n => n.id === "jog_result")).toBe(false);
    const suffix = family.startsWith("universal") ? "" : ".value";
    for (const id of ["n9"+suffix, "n12"+suffix, "filament_load_1", "filament_unload_1"]) {
     const node = nodes.find(n => n.id === id);
     if (!node) throw Error("Missing filament control " + id);
     expect(node.clip, id).toEqual(node.bounds);
     expect(node.bounds.height, id).toBeGreaterThan(0);
    }
   } finally { driver.runtime.dispose(); }
  });
 }
}

for (const family of ["printer", "universal", "universal-small", "universal-large"]) {
 const layouts = family === "universal-large" ? large_panels : panels;
 for (const [width, height, shape] of layouts) {
  it(`${family} requires compatible filament evidence for every step at ${width} × ${height}`, async () => {
   const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width, height, shape,
    orientation: width < height ? "portrait" : "landscape"}, controls: "two_button"});
   try {
    driver.send({kind: "machine_snapshot", snapshot: ready});
    const request = request_controller_screen(driver, family, "filament.yaml");
    expect(request.interface_id).toBe(family);
    const opened = await deliver_authored(driver, request);
    expect(opened.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
    const nodes = frame(opened).nodes;
    const shift = family === "universal-large" && width >= 700 ? 16 : height < 160 ? -1 : 0;
    const suffix = family === "printer" ? ".value" : "";
    const measured = "n" + (9 + shift) + suffix;
    const target = "n" + (12 + shift) + suffix;
    const blocker = "n" + (13 + shift) + ".message";
    expect(nodes.find(node => node.id === measured)?.text).toBe("204.5 °C");
    expect(nodes.find(node => node.id === target)?.text).toBe("205 °C");
    expect(nodes.some(node => node.id === blocker)).toBe(false);
    expect(nodes.some(node => node.id === "filament_feed_rate")).toBe(true);
    const cold = driver.send({kind:"machine_snapshot", snapshot:{
     ...ready, timestamp:driver.now + 1, capabilities:{...ready.capabilities, "jog.extruder.ready":false},
     temperatures:{nozzle:{value:0, unit:"celsius", validity:"known", observed_at:1}}, targets:{},
    }});
    expect(cold.some(effect => effect.kind === "machine_request")).toBe(false);
    const cold_nodes = frame(cold).nodes;
    expect(cold_nodes.find(node => node.id === measured)?.text).toBe("0 °C");
    expect(cold_nodes.find(node => node.id === target)?.text).toBe("No reading");
    for (const [id] of steps) expect(cold_nodes.find(node => node.id === id)?.interaction.enabled).toBe(false);
    for (const patch of blocked) {
     const effects = driver.send({kind: "machine_snapshot", snapshot: {...ready, timestamp: driver.now + 1, ...patch}});
     expect(effects.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
     const current = frame(effects).nodes;
     const context = JSON.stringify(patch);
     expect(current.some(node => node.id === "filament_feed_rate"), context).toBe(false);
     if (patch.interface_profile?.extruder === false) {
      expect(current.some(node => node.id === "capability_placeholder"), context).toBe(true);
      for (const [id] of steps) expect(current.some(node => node.id === id), context).toBe(false);
      continue;
     }
     expect(current.find(node => node.id === blocker)?.text, context).toBeTruthy();
     for (const [id] of steps) expect(current.find(node => node.id === id)?.interaction.enabled, context).toBe(false);
    }
    for (const [index, [node_id, delta]] of steps.entries()) {
     const state = ["idle", "selected", "complete", "unknown"][index]!;
     const restored = driver.send({kind: "machine_snapshot", snapshot: {...ready, timestamp: driver.now + 1,
      job: {state}, capabilities: playbackIdle}});
     const allowed = frame(restored).nodes;
     expect(allowed.some(node => node.id === blocker)).toBe(false);
     expect(allowed.some(node => node.id === "filament_feed_rate")).toBe(true);
     for (const [id] of steps) expect(allowed.find(node => node.id === id)?.interaction.enabled).toBe(true);
     const focused = driver.send({kind: "input", event:{kind: "focus", source: "button", node_id, repeat: false, timestamp: driver.now + 1}});
     expect(focused.filter(effect => effect.kind === "machine_request")).toEqual([]);
     const sent = driver.send({kind: "input", event:{kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}});
     const requests = sent.filter(effect => effect.kind === "machine_request");
     expect(requests.map(effect => effect.intent)).toEqual([{kind: "jog", axis: "E", delta, feed_rate: 60}]);
     const pending = frame(sent).nodes;
     expect(pending.find(node => node.id === "jog_result")?.text).toBe("Sending…");
     for (const [id] of steps) expect(pending.find(node => node.id === id)?.interaction.enabled).toBe(false);
     const denied = driver.send({kind: "machine_completed", key: requests[0]!.key, delivery_state: "not_sent",
      result: {ok: false, error: {code: "permission_denied", message: "Synthetic refusal", retryable: false}}});
     expect(denied.filter(effect => effect.kind === "machine_request")).toEqual([]);
     expect(frame(denied).nodes.find(node => node.id === "jog_result")?.text).toBe("Step not sent");
    }
   } finally { driver.runtime.dispose(); }
  });
 }
}
