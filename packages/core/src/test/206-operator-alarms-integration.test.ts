// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
const viewports = [
 { width: 800, height: 480, shape: "rect" },
 { width: 320, height: 240, shape: "rect" },
 { width: 172, height: 640, shape: "rect" },
 { width: 360, height: 360, shape: "round" },
] as const;
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Hold", timestamp: 1000,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, job: { state: "idle" },
 alarms: [{ code: "first", message: "Probe failed to trigger" }, { code: "last", message: "Inspect the probe connection" }],
};

it.each(["universal", "universal-small"])("%s keeps the laser door reading visible on compact Home layouts", async family => {
 for (const [width, height] of [[172, 640], [256, 144], [360, 360], [320, 320]] as const) {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: {...config().viewport, width, height, shape: width === 320 ? "round" : "rect"}});
  const idle: MachineSnapshot = {...snapshot, alarms: [], machine_state: "Idle",
   interface_profile: {status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0, laser: true, cnc: false, printer: false,
    plotter: false, lathe: false, extruder: false, heated_bed: false, spindle: false, probe: false, fan: false,
    hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
    hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: ""}};
  try {
   driver.send({kind: "machine_snapshot", snapshot: idle});
   const initial = frame(await load_controller_screen(driver, family, "home.yaml", "home.yaml"));
   expect(initial.nodes.some(n => n.id.endsWith("_door_light"))).toBe(false);
   for (const door of ["open", "closed", "unknown"] as const) {
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...idle, door, timestamp: driver.now + 1}});
    expect(effects.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
    const nodes = frame(effects).nodes;
    const lamp = nodes.find(n => n.id.endsWith("_door_light"));
    expect(Boolean(lamp)).toBe(door !== "unknown");
    if (lamp) {
     expect(lamp.clip).toEqual(lamp.bounds);
     for (const text of ["Idle", "Door " + door]) {
      const item = nodes.find(n => n.text === text)!;
      expect(item.clip).toEqual(item.bounds);
      if (text === "Idle" && width === 320) {
       expect(item.bounds.width).toBeGreaterThanOrEqual(80);
       expect(lamp.bounds.y + lamp.bounds.height).toBeLessThanOrEqual(item.bounds.y);
      }
     }
    }
   }
   const other = frame(driver.send({kind: "machine_snapshot", snapshot: {...idle, door: "open",
    interface_profile: {...idle.interface_profile!, laser: false, printer: true}, timestamp: driver.now + 1}}));
   expect(other.nodes.some(n => n.id.endsWith("_door_light"))).toBe(false);
  } finally { driver.runtime.dispose(); }
 }
});

const shared_health = families.filter(family => family !== "universal-small" && family !== "universal-large");
for (const [width, height] of [[700,400], [800,480]] as const) {
 it.each(shared_health)(`%s keeps health reports beside machine state at ${width} × ${height}`, async family => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: {...config().viewport, width, height, shape: "rect", orientation: "landscape"}});
  try {
   driver.send({kind:"machine_snapshot", snapshot});
   const opened = await load_controller_screen(driver, family, "health-center.yaml",
    "shared/machine-v1/diagnostics/health.yaml");
   // A return to Idle alone does not clear a report that still contains an alarm.
   const summaries = ["alarm_notice.message", "alarm_unavailable.text", "n8.text"];
   for (const [machine_state, count, timestamp, summary_id, expected] of [
    ["Hold", 2, 1000, "alarm_notice.message", "Reported alarms: 2"],
    ["Idle", 1, 1001, "alarm_notice.message", "Reported alarms: 1"],
    ["UNKNOWN", 0, 1002, "alarm_unavailable.text", "Alarm status unavailable"],
    ["Idle", 0, 1003, "n8.text", "No alarms reported"],
   ] as const) {
    const effects = timestamp === snapshot.timestamp ? opened : driver.send({kind:"machine_snapshot", snapshot:{
     ...snapshot, machine_state, timestamp, alarms:snapshot.alarms.slice(0,count),
    }});
    expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
    const nodes = frame(effects).nodes;
    const state = nodes.find(n => n.id === "n7");
    const summary = nodes.find(n => n.id === summary_id);
    if (!state || !summary) throw Error(`Missing health state or ${summary_id} for ${machine_state}`);
    expect(nodes.filter(n => summaries.includes(n.id))).toHaveLength(1);
    expect(state.text).toBe(machine_state === "UNKNOWN" ? "Waiting for status" : machine_state);
    expect(summary.text).toBe(expected);
    expect(state.clip).toEqual(state.bounds);
    expect(summary.clip).toEqual(summary.bounds);
    expect(state.bounds.x + state.bounds.width).toBeLessThan(summary.bounds.x);
    expect(Math.max(state.bounds.y,summary.bounds.y)).toBeLessThan(
     Math.min(state.bounds.y + state.bounds.height,summary.bounds.y + summary.bounds.height));
    const diagnostics = nodes.find(n => n.id === "n14");
    const readings = nodes.find(n => n.id === "n15");
    if (!diagnostics || !readings) throw Error("Missing final health navigation row");
    expect(diagnostics.bounds.y).toBe(readings.bounds.y);
    for (const link of [diagnostics,readings]) {
     expect(link.bounds.height).toBeGreaterThan(0);
     expect(link.clip).toEqual(link.bounds);
    }
   }
   // An active alarm with details still pending must not retain the previous clear message.
   const pending = driver.send({kind:"machine_snapshot",snapshot:{
    ...snapshot,machine_state:"Alarm:1",timestamp:1004,alarms:[],
   }});
   expect(pending.some(e => e.kind === "machine_request")).toBe(false);
   const alarm = frame(pending).nodes;
   expect(alarm.some(n => n.id === "~alarm.panel")).toBe(true);
   expect(alarm.find(n => n.id === "~alarm.reason")?.text).toContain("Alarm · cause unknown");
   expect(alarm.some(n => n.id === "n8.text" || n.text === "No alarms reported")).toBe(false);
  } finally { driver.runtime.dispose(); }
 });
}

const compact_health = [
 {width:172,height:640,shape:"rect"},
 {width:256,height:144,shape:"rect"},
 {width:320,height:240,shape:"rect"},
 {width:240,height:240,shape:"round"},
 {width:640,height:172,shape:"rect"},
] as const;

for (const size of compact_health) {
 it.each(["cnc","universal-small"])(`%s distinguishes active and unavailable alarms at ${size.width} × ${size.height}`, async family => {
  const viewport = {...config().viewport,...size,
   orientation:size.width < size.height ? "portrait" as const : "landscape" as const};
  const driver = new Driver({registry:COMPONENT_REGISTRY,viewport,controls:"two_button"});
  const neutral_id = size.height === 144 ? "n7" : "n8";
  try {
   driver.send({kind:"machine_snapshot",snapshot});
   const initial = frame(await load_controller_screen(driver,family,"health-center.yaml",
    family === "cnc" ? "shared/machine-v1/diagnostics/health.yaml" : "health-center.yaml"));
   const alert = initial.nodes.find(n => n.id === "alarm_notice");
   if (!alert) throw Error("Missing active alarm summary");
   expect(alert.text).toBe("Reported alarms: 2");
   expect(alert.clip).toEqual(alert.bounds);
   expect(initial.nodes.some(n => n.id === neutral_id)).toBe(false);
   if (size.width === 640) {
    const state = initial.nodes.find(n => n.id === "n7");
    if (!state) throw Error("Missing machine state beside the alarm");
    expect(state.bounds.y).toBe(alert.bounds.y);
    expect(state.bounds.x + state.bounds.width).toBeLessThan(alert.bounds.x);
    expect(alert.style.text_role).toBe("body");
   }
   for (const [machine_state,expected] of [["Unknown","Alarm status unavailable"],["Idle","No alarms reported"]] as const) {
    const effects = driver.send({kind:"machine_snapshot",snapshot:{
     ...snapshot, machine_state, alarms:[], timestamp:snapshot.timestamp + driver.now + 1,
    }});
    expect(effects.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
    const view = frame(effects);
    expect(view.nodes.some(n => n.id === "alarm_notice")).toBe(false);
    const summary = view.nodes.find(n => n.id === neutral_id);
    if (!summary) throw Error("Missing neutral alarm summary");
    expect(summary.text).toBe(expected);
    expect(summary.clip).toEqual(summary.bounds);
    expect(summary.style.foreground).not.toBe(alert.style.foreground);
    expect(summary.style.background).not.toBe(alert.style.background);
   }
  } finally { driver.runtime.dispose(); }
 });
}

const round_health = families.filter(family => family !== "universal-large")
 .flatMap(family => [320, 360, 480].map(width => [family, width] as const));
it.each(round_health)("%s reveals All observations from round Health at %i pixels", async (family, width) => {
 const small = family === "universal-small";
 const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: {...config().viewport, width, height: width, shape: "round"}});
 try {
  driver.send({kind: "machine_snapshot", snapshot: {...snapshot, alarms: [], machine_state: "Idle"}});
  const view = frame(await load_controller_screen(driver, family, "health-center.yaml",
   small ? "health-center.yaml" : "shared/machine-v1/diagnostics/health.yaml"));
  const files = view.nodes.find(n => n.text === "Files")!;
  const alarms = view.nodes.find(n => n.text === "Alarms")!;
  expect(files.bounds.y).toBe(alarms.bounds.y);
  expect(view.nodes.find(n => n.text === "Link")?.bounds.y).toBe(files.bounds.y);
  const last = view.nodes.find(n => n.text === "All observations")!;
  if (width >= 360) expect(last.clip).toEqual(last.bounds);
  driver.send({kind: "input", event: {kind: "focus", node_id: files.id, source: "button", timestamp: driver.now + 1, repeat: false}});
  let current = view;
  for (const label of ["Network observations", "Diagnostics", "All observations"]) {
   current = frame(driver.send({kind: "input", event: {kind: "focus_next", source: "button", timestamp: driver.now + 1, repeat: false}}));
   const focused = current.nodes.find(n => n.id === current.focus_id)!;
   expect(focused.text).toBe(label);
   expect(focused.clip).toEqual(focused.bounds);
  }
  const effects = driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
  expect(effects.some(e => e.kind === "machine_request")).toBe(false);
  expect(effects.find(e => e.kind === "read_content")?.path).toBe(
   small ? "observation-center.yaml" : "shared/machine-v1/information/overview.yaml");
 } finally { driver.runtime.dispose(); }
});

it.each(families)("%s shows a door indicator only for an explicit door observation", async family => {
 const viewport = viewports[family === "universal-small" ? 3 : 0];
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
 try {
  const idle: MachineSnapshot = {...snapshot, alarms: [], machine_state: "Idle"};
  driver.send({kind: "machine_snapshot", snapshot: idle});
  const path = "shared/machine-v1/diagnostics/alarms.yaml";
  const initial = frame(await load_controller_screen(driver, family, family.startsWith("universal-") ? "alarms.yaml" : path, path));
  expect(initial.nodes.some(n => n.id.endsWith("_door_light"))).toBe(false);
  for (const door of ["open", "closed", "unknown"] as const) {
   const effects = driver.send({kind: "machine_snapshot", snapshot: {...idle, door, timestamp: driver.now + 1}});
   expect(effects.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
   const nodes = frame(effects).nodes;
   expect(nodes.some(n => n.text === door)).toBe(true);
   expect(nodes.some(n => n.id.endsWith("_door_light"))).toBe(door !== "unknown");
  }
 } finally { driver.runtime.dispose(); }
});

it.each(families)("%s reads alarms while connected and closes the alarm dialog when recovery interrupts it", async family => {
 for (const viewport of viewports) {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, ...viewport } });
  try {
   driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, alarms: [] } });
   const empty = frame(await load_controller_screen(driver, family, "shared/machine-v1/diagnostics/alarms.yaml", "shared/machine-v1/diagnostics/alarms.yaml"));
   expect(empty.nodes.some(node => node.id === "read-alarm-messages")).toBe(false);
   driver.send({ kind: "machine_snapshot", snapshot });
   const open = () => {
    driver.send({ kind: "input", event: { kind: "focus", node_id: "read-alarm-messages", timestamp: driver.now + 1, source: "button", repeat: false } });
    const opened = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
    const dialog = opened.find(effect => effect.kind === "platform_dialog");
    if (!dialog) throw new Error(`Expected Alarms dialog for ${family} at ${viewport.width} × ${viewport.height} while connected`);
    expect(dialog.dialog.text).toContain("Probe failed to trigger\n\nInspect the probe connection");
    expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
    return dialog;
   };
   const dialog = open();
   const returned = frame(driver.send({ kind: "dialog_result", key: dialog.key, dialog_id: dialog.dialog.id, result: "done" }));
   expect(returned.focus_id).toBe("read-alarm-messages");

   const interrupted_dialog = open();
   const interrupted = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, connection_state: "disconnected" } });
   expect(interrupted.some(effect => effect.kind === "cancel" && effect.key.request_id === interrupted_dialog.key.request_id)).toBe(true);
   expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
   const recovered = frame(driver.send({ kind: "machine_snapshot", snapshot }));
   expect(recovered.focus_id).toBe("read-alarm-messages");
  } finally {
   driver.runtime.dispose();
  }
 }
});

it("keeps an alarm without details distinct from an empty normal report", async () => {
 for (const path of ["shared/gestures-v1/machine-status.yaml", "shared/machine-v1/diagnostics/alarms.yaml"]) {
  for (const viewport of viewports) {
   const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, ...viewport } });
   try {
    driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, alarms: [] } });
    const normal = frame(await load_controller_screen(driver, "cnc", path, path));
    expect(normal.nodes.some(node => node.text === "No alarms reported")).toBe(true);
    for (const machine_state of ["Alarm", "Alarm:1"]) {
     const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, machine_state, alarms: [] } });
     const nodes = frame(effects).nodes;
     expect(nodes.some(node => node.id === "~alarm.panel")).toBe(true);
     expect(nodes.some(node => node.text === "No alarms reported")).toBe(false);
     expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    }
   } finally {
    driver.runtime.dispose();
   }
  }
 }
});

it.each(families)("%s distinguishes reported alarms, missing details and clearance on both entry paths", async family => {
 const small = family === "universal-small";
 const viewport = small ? viewports[3] : viewports[0];
 for (const [path, destination] of [["alarms.yaml", "alarms"], ["health-center.yaml", "health"]] as const) {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: { ...config().viewport, ...viewport } });
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const loaded = await load_controller_screen(driver, family, path, `shared/machine-v1/diagnostics/${destination}.yaml`);
   const summary = destination === "health";
   const report = summary ? "Reported alarms: 2" : "Probe failed to trigger\nInspect the probe connection";
   const report_id = small || family === "universal-large" ? "alarm_notice.label" : "alarm_notice.message";
   expect(frame(loaded).nodes.some(node => node.text === report && (!summary || node.id === report_id))).toBe(true);
   for (const [machine_state, timestamp, expected] of [
    ["Alarm:1", 1001, "Alarm · cause unknown"],
    ["Unknown", 1002, "Alarm status unavailable"],
    ["UNKNOWN", 1003, "Alarm status unavailable"],
    ["Idle", 0, "Alarm status unavailable"],
    ["Idle", 1004, "No alarms reported"],
   ] as const) {
    const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, machine_state, timestamp, alarms: [] } });
    const nodes = frame(effects).nodes;
    if (machine_state === "Alarm:1") {
     expect(nodes.find(node => node.id === "~alarm.reason")?.text).toBe(expected + "\nController halted. Check before unlocking.");
     expect(nodes.some(node => node.id === "~alarm.panel")).toBe(true);
    } else {
     expect(nodes.map(node => node.text), `${family}/${path} state=${machine_state} timestamp=${timestamp}`).toContain(expected);
     expect(nodes.some(node => node.text === "No alarms reported")).toBe(expected === "No alarms reported");
     expect(nodes.some(node => node.id === "~alarm.panel")).toBe(false);
    }
    expect(nodes.some(node => node.id === "alarm_notice")).toBe(false);
    expect(nodes.some(node => node.id === "read-alarm-messages")).toBe(false);
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   }
  } finally {
   driver.runtime.dispose();
  }
 }
});
