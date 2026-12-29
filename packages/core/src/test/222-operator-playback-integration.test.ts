// External
import { existsSync } from "node:fs";
import { expect, it } from "bun:test";
// Ours
import { operator_displays } from "./operator_displays";
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, load_authored_screen, load_controller_screen, supported_size } from "./runtime_helpers";

const processes = ["printer", "cnc", "laser", "plotter", "lathe"] as const;
const families = [
 "printer", "cnc", "laser", "plotter", "lathe", "marlin", "smoothie-glcd", "prusa",
 "universal", "universal-large", "universal-small",
] as const;
const displays = operator_displays.map(({display}) => display);
const compact_circle = operator_displays.find(panel => panel.id === "esp-round-chord")!.display;
const landscape = operator_displays.find(panel => panel.id === "panel-landscape")!.display;

const routes = families.flatMap(family => {
 const fixedProcess = processes.find(process => family === process) ?? "printer";
 const available = family.startsWith("universal") ? processes : [fixedProcess];
 return [
  { family, route: "job.yaml", process: fixedProcess },
  ...available.map(process => ({ family, route: `run-${process}.yaml`, process })),
 ];
});

const shared_playback = "shared/machine-v1/printing/playback.yaml";
/** A set keeps an old page name only while something links to it; otherwise open the shared screen. */
const entry_path = (family: string, route: string): string =>
 existsSync(new URL(`../../../../examples/interface-sets/${family}/${route}`, import.meta.url)) ? route : shared_playback;

it.each(routes.filter(item => item.route.startsWith("run-")))(
 "$family $route keeps Pause and file identity visible alongside reported times", async ({family, route, process}) => {
  const width = family === "universal-large" ? 600 : 320;
  const height = width === 600 ? 400 : 320;
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: {...config().viewport, width, height, shape: "rect"}});
  const elapsed = {value: 359999, unit: "second", validity: "known", observed_at: 1000} as const;
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
   capabilities: {"job.pause": true}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: {state: "running", elapsed_s: elapsed, remaining_s: {...elapsed, value: 3909},
    percent: {...elapsed, value: 32, unit: "percent"}}, interface_profile: process_profile(process),
  };
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const loaded = await load_controller_screen(driver, family, entry_path(family, route), shared_playback);
   expect(loaded.some(e => e.kind === "machine_request")).toBe(false);
   const view = frame(loaded);
   for (const text of ["File name not reported", "1:05:09", "Elapsed 99:59:59", "Pause"]) {
    const node = view.nodes.find(n => n.text === text)!;
    expect(node.bounds.height).toBeGreaterThan(0);
    expect(node.clip).toEqual(node.bounds);
   }
   const job = {...snapshot.job, remaining_s: {...elapsed, validity: "stale" as const}};
   const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, job, timestamp: 2000}});
   expect(effects.some(e => e.kind === "machine_request")).toBe(false);
   const fallback = frame(effects);
   expect(fallback.nodes.some(n => n.text === "1:05:09")).toBe(false);
   expect(fallback.nodes.some(n => n.id.endsWith(".time") && n.text?.startsWith("5999"))).toBe(true);
  } finally { driver.runtime.dispose(); }
 });

const playback_cases = routes.flatMap(route => operator_displays
 .filter(({display}) => supported_size(route.family,display.width,display.height))
 .map(({id,display}) => [route.family,route.route,id,route.process,display] as const));

const laser_home_cases = operator_displays.filter(({display}) =>
 supported_size("laser", display.width, display.height));

it.each(laser_home_cases)("laser home on %s keeps its title readable and structured", async ({display}) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY,
  viewport: {...config().viewport, ...display}});
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
  job: {state: "idle"}, interface_profile: process_profile("laser"),
 };
 try {
  driver.send({kind: "machine_snapshot", snapshot});
  const effects = await load_controller_screen(driver, "laser", "home.yaml", shared_playback);
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const view = frame(effects);
  const title = view.nodes.find(node => node.text === "Laser");
  expect(title?.bounds.height).toBeGreaterThan(0);
  expect(title?.clip).toEqual(title?.bounds);
  if (display.height > 159) expect(view.nodes.some(node => node.a11y.role === "heading")).toBe(true);
  const opened = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp: 1001, door: "open"}});
  expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
  const warning = frame(opened).nodes.find(node => node.text === "Door reported open");
  expect(warning?.clip).toEqual(warning?.bounds);
  const closed = frame(driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp: 1002, door: "closed"}}));
  expect(closed.nodes.some(node => node.text === "Door reported open")).toBe(false);
 } finally { driver.runtime.dispose(); }
});

it("laser job menu links preserve their destinations and return state on the 480 px panel", async () => {
 const display = operator_displays.find(panel => panel.id === "panel-480")!.display;
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...display}});
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: {"job.pause": true, "job.resume": true}, axes: {}, outputs: {},
  temperatures: {}, alarms: [], job: {state: "running", path: "/sd/fixture.gcode"},
  interface_profile: process_profile("laser"),
 };
 try {
  driver.send({kind: "machine_snapshot", snapshot});
  const loaded = await load_controller_screen(driver, "laser", "job.yaml", shared_playback);
  expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
  const origin = driver.runtime.get_snapshot().screen_id;
  for (const [label, target, path] of [
   ["Laser monitor", "laser-run-laser", "run-laser.yaml"],
   ["Job recovery", "machine-v1-jobs-recovery", "shared/machine-v1/jobs/recovery.yaml"],
   ["Detailed timing", "machine-v1-information-live-job-time", "shared/machine-v1/information/live-job-time.yaml"],
  ] as const) {
   const entry = frame(loaded).nodes.find(node => node.id.endsWith(".destination") && node.a11y.label === label);
   if (!entry) throw new Error(`Missing menu link ${label}`);
   expect(entry.clip).toEqual(entry.bounds);
   driver.send({kind: "input", event: {
    kind: "focus", node_id: entry.id, source: "button", timestamp: driver.now + 1, repeat: false,
   }});
   const activated = driver.send({kind: "input", event: {
    kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false,
   }});
   expect(activated.some(effect => effect.kind === "machine_request")).toBe(false);
   const destination = activated.find(effect => effect.kind === "read_content");
   if (!destination || destination.kind !== "read_content") throw new Error(`Missing navigation request for ${label}`);
   expect(destination.path).toBe(path);
   await deliver_authored(driver, destination);
   expect(driver.runtime.get_snapshot().screen_id).toBe(target);
   const returned = driver.send({kind: "input", event: {
    kind: "back", source: "button", timestamp: driver.now + 1, repeat: false,
   }});
   expect(returned.some(effect => effect.kind === "machine_request")).toBe(false);
   expect(driver.runtime.get_snapshot().screen_id).toBe(origin);
  }
 } finally { driver.runtime.dispose(); }
});

it.each(playback_cases)(
 "%s %s on %s requires a current observation before showing completion",
 async (family, route, _id, process, display) => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, ...display } });
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
   capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: { state: "complete", path: "/sd/fixture.gcode" },
   interface_profile: process_profile(process),
  };
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const loaded = await load_controller_screen(driver, family, entry_path(family, route), shared_playback);
   expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
   const complete = frame(loaded);
   expect_visible_feedback(complete, "Program complete");
   expect(complete.nodes.some(node => node.a11y.label === "Choose next file")).toBe(true);
   expect(complete.nodes.some(node => node.text === "Completed file: /sd/fixture.gcode")).toBe(true);
   expect(complete.nodes.some(node => ["Pause", "Resume"].includes(node.a11y.label ?? ""))).toBe(false);
   const interrupted = driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, connection_state: "disconnected", machine_state: "unknown",
   } });
   expect(interrupted.some(effect => effect.kind === "machine_request")).toBe(false);
   expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
   expect(frame(interrupted).nodes.some(node => node.a11y.label === "Choose next file")).toBe(false);

   const stale = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 0 } });
   expect(stale.some(effect => effect.kind === "machine_request")).toBe(false);
   const unconfirmed = frame(stale);
   expect_visible_feedback(unconfirmed, "Completion unconfirmed");
   expect_visible_feedback(unconfirmed, "Last report is stale");
   expect(unconfirmed.nodes.some(node => node.text === "Program complete")).toBe(false);
   expect(unconfirmed.nodes.some(node => node.a11y.label === "Choose next file")).toBe(false);
   expect(unconfirmed.nodes.some(node => node.text?.startsWith("Completed file"))).toBe(false);
   const unidentified = frame(driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, timestamp: 1001, job: { state: "complete" },
   } }));
   expect(unidentified.nodes.some(node => node.text === "Completed file unavailable")).toBe(true);
  } finally {
   driver.runtime.dispose();
  }
 },
);
const cases = playback_cases.flatMap(([family,route,id,process,display]) =>
 (["Pause", "Resume"] as const).map(action => [family, route, id, action, process, display] as const));

function expect_visible_feedback(rendered: ReturnType<typeof frame>, text: string) {
 const feedback = rendered.nodes.find(node => node.text === text);
 expect(feedback?.bounds.height).toBeGreaterThan(0);
 expect(feedback?.clip.height).toBe(feedback?.bounds.height);
}

/** Match the installed process for conditional monitor routes. */
function process_profile(process: typeof processes[number]): NonNullable<MachineSnapshot["interface_profile"]> {
 return {
  status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0,
  printer: process === "printer", cnc: process === "cnc", laser: process === "laser",
  plotter: process === "plotter", lathe: process === "lathe",
  extruder: false, heated_bed: false, spindle: false, probe: false, fan: false,
  hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
  hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
 };
}

it.each(routes.filter(item => item.route === "run-plotter.yaml"))("$family checks plotter progress and tool identity independently of file selection", async ({family, route}) => {
 const display = family === "universal-small" ? compact_circle : landscape;
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...display}});
 const tool = {value: 0, unit: "index", observed_at: 1000, validity: "known"} as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: {"job.resume": true}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
  job: {state: "running", path: "/sd/drawing.gcode"}, tool, interface_profile: process_profile("plotter"),
 };
 try {
  driver.send({kind: "machine_snapshot", snapshot});
  const opened = frame(await load_controller_screen(driver, family, route, shared_playback));
  expect(opened.nodes.find(node => node.id === "plotter_tool.value_mono")?.text).toBe("0");
  for (const [value, unit, validity, expected, graphic] of [
   [0, "percent", "known", "0 %", true], [100, "percent", "known", "100 %", true],
   [75.5, "percent", "stale", "Stale", false], [20, "bytes", "known", "No reading", false],
   [101, "percent", "known", "No reading", false], [-1, "percent", "known", "No reading", false],
  ] as const) {
   const effects = driver.send({kind: "machine_snapshot", snapshot: {
    ...snapshot, timestamp: driver.now + 1001, tool: {...tool, validity: "stale"},
    job: {...snapshot.job, percent: {value, unit, validity, observed_at: 1000}},
   }});
   const nodes = frame(effects).nodes;
   expect(nodes.find(node => node.id === "plotter_tool.value_mono")?.text).toBe("Stale");
   const id = family === "universal-large" ? "n79" : "n63";
   expect(nodes.find(node => node.id === id)?.text).toBe(expected);
   expect(nodes.some(node => node.id === id + "-progress")).toBe(graphic);
   expect(effects.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
  }
  const paused = frame(driver.send({kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: driver.now + 1001, job: {state: "paused"},
  }}));
  expect(paused.nodes.find(n => n.id === "locked-job-pause.message")?.text).toBe("Resume needs a reported file");
  expect(paused.nodes.some(n => n.a11y.label === "Resume")).toBe(false);
  const invalid_time = frame(driver.send({kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: driver.now + 1001, job: {state: "running",
    elapsed_s: {...tool, unit: "second", value: -1}, remaining_s: {...tool, unit: "minute", value: 90}},
  }}));
  expect(invalid_time.nodes.some(n => n.id === "job_countdown" || n.id === "rail_countdown")).toBe(false);
  expect(invalid_time.nodes.some(n => n.text === "1:30")).toBe(false);
  for (const state of ["unknown", "idle"] as const) {
   const effects = driver.send({kind: "machine_snapshot", snapshot: {
    ...snapshot, machine_state: "Idle", timestamp: driver.now + 1001, job: {state},
   }});
   const nodes = frame(effects).nodes;
   expect(nodes.some(n => n.text === "No job running")).toBe(state === "idle");
   expect(nodes.some(n => n.text === "Job status unavailable")).toBe(state === "unknown");
   expect(effects.some(e => e.kind === "machine_request" || e.kind === "read_content")).toBe(false);
  }
 } finally { driver.runtime.dispose(); }
});

it.each(routes.filter(item => item.route === "run-printer.yaml"))("$family distinguishes stale layer and temperature readings during printing", async ({family, route}) => {
 const compact = family === "universal-small";
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, ...(compact ? compact_circle : landscape) } });
 const layer = { value: 37, unit: "layer", validity: "known", observed_at: 1000 } as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, alarms: [],
  temperatures: { hotend: { ...layer, unit: "celsius", value: 202 } },
  job: { state: "running", path: "/sd/fixture.gcode", layer, layer_count: { ...layer, value: 210 },
   remaining_s: { ...layer, value: 3909, unit: "second" }, elapsed_s: { ...layer, value: 1810, unit: "second" } },
  interface_profile: { ...process_profile("printer"), extruder: true, hotend_output: "hotend", hotend_unit: "celsius" },
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const result = await load_controller_screen(driver, family, entry_path(family, route), shared_playback);
  const texts = frame(result).nodes.map(node => node.text);
  expect(texts).toContain("37 / 210");
  expect(texts).toContain("202 °C");
  expect(texts.includes("1:05:09")).toBe(!compact);
  const effects = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: 1001, temperatures: { hotend: { ...layer, value: 202, validity: "stale", unit: "celsius" } },
   job: { ...snapshot.job, layer: { ...layer, validity: "stale" }, remaining_s: undefined },
  } });
  const stale = frame(effects).nodes.map(node => node.text);
  expect(stale).toContain("Stale / 210");
  expect(stale).toContain("Stale");
  expect(stale).not.toContain("1:05:09");
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(routes.filter(item => item.route === "run-laser.yaml").flatMap(item =>
 displays.filter(display => supported_size(item.family, display.width, display.height))
  .map(display => ({...item, display}))))(
 "$family laser monitor at $display reports only current power in percent", async ({family, route, display}) => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...display}});
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
   capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: {state: "running", path: "/sd/fixture.gcode"}, interface_profile: process_profile("laser"),
  };
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const initial = frame(await load_controller_screen(driver, family, route, shared_playback));
   const label = initial.nodes.find(n => n.text === (family === "universal-large" ? "Laser power" : "Power"))!;
   const reading = initial.nodes[initial.nodes.indexOf(label) + 1];
   if (!reading) throw new Error("Missing playback reading");
   expect(reading.text).toBe("No reading");
   for (const [value, unit, validity, text, valid] of [
    [0, "percent", "known", "0 %", true], [37.25, "percent", "known", "37.25 %", true],
    [100, "percent", "known", "100 %", true], [99, "percent", "stale", "Stale", false],
    [45, "watts", "known", "No reading", false], [101, "percent", "known", "No reading", false],
   ] as const) {
    const timestamp = driver.now + 1;
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp,
     laser: {power: {value, unit, validity, observed_at: timestamp}}}});
    expect(effects.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
    const nodes = frame(effects).nodes;
    expect(nodes.find(n => n.id === reading.id)?.text).toBe(text);
    expect(nodes.some(n => n.id === "laser_level")).toBe(valid && display.height > 240);
   }
  } finally { driver.runtime.dispose(); }
 });

it.each(routes.filter(item => item.route.startsWith("run-") && supported_size(item.family, 320, 320)))(
 "$family $route keeps Cancel visible below playback and adjustment on a 320 px circle", async ({family, route, process}) => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: {...config().viewport, shape: "round", width: 320, height: 320}});
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
   capabilities: {"job.pause": true}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: {state: "running", path: "/sd/fixture.gcode",
    percent: {value: 32, unit: "percent", validity: "known", observed_at: 1000}},
   interface_profile: {...process_profile(process), extruder: process === "printer"},
  };
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const {nodes} = frame(await load_controller_screen(driver, family, entry_path(family, route), shared_playback));
   const adjustment = process === "printer" ? "Adjust flow" : process === "laser" ? "Adjust laser scale" : "Adjust feed";
   const pause = nodes.find(n => n.text === "Pause")!;
   const adjust = nodes.find(n => n.text === adjustment)!;
   expect(adjust.bounds.y).toBe(pause.bounds.y);
   expect(adjust.bounds.x).toBeGreaterThan(pause.bounds.x + pause.bounds.width);
   for (const text of ["Pause", adjustment, "Cancel…"]) {
    const button = nodes.find(n => n.kind === "button" && n.text === text);
    expect(button?.bounds.height).toBeGreaterThanOrEqual(28);
    expect(button?.clip).toEqual(button?.bounds);
   }
   const cancel = nodes.find(n => n.text === "Cancel…")!;
   const guide = nodes.find(n => n.text === "Recovery guide")!;
   driver.send({kind: "input", event: {kind: "focus", node_id: cancel.id,
    source: "button", timestamp: driver.now + 1, repeat: false}});
   const revealed = frame(driver.send({kind: "input", event: {kind: "focus_next",
    source: "button", timestamp: driver.now + 1, repeat: false}}));
   expect(revealed.focus_id).toBe(guide.id);
   const focused = revealed.nodes.find(n => n.id === guide.id)!;
   expect(focused.clip).toEqual(focused.bounds);
  } finally { driver.runtime.dispose(); }
 });

it.each(routes.filter(item => item.route.startsWith("run-") && supported_size(item.family, 360, 360)))(
 "$family $route only paints a ring for a current bounded percentage", async ({family, route, process}) => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...compact_circle}});
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
   capabilities: {"job.pause": true}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: {state: "running", path: "/sd/fixture.gcode"}, interface_profile: process_profile(process),
  };
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const initial = frame(await load_controller_screen(driver, family, entry_path(family, route), shared_playback));
   expect(initial.nodes.some(n => n.kind === "canvas" && n.a11y.label === "Job progress")).toBe(false);
   for (const [value, unit, validity, text, visible] of [
    [0, "percent", "known", "0 %", true], [32.5, "percent", "known", "32.5 %", true],
    [32.5, "percent", "stale", "Stale", false], [42, "bytes", "known", "No reading", false],
    [101, "percent", "known", "No reading", false], [100, "percent", "known", "100 %", true],
   ] as const) {
    const timestamp = driver.now + 1;
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp,
     job: {...snapshot.job, percent: {value, unit, validity, observed_at: timestamp}}}});
    expect(effects.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
    const nodes = frame(effects).nodes;
    const ring = nodes.find(n => n.kind === "canvas" && n.a11y.label === "Job progress");
    expect(Boolean(ring)).toBe(visible);
    if (ring) expect(ring.clip).toEqual(ring.bounds);
    expect(nodes.some(n => n.text === text)).toBe(true);
    expect(nodes.some(n => n.a11y.label === "Pause" && n.interaction.enabled)).toBe(true);
   }
  } finally { driver.runtime.dispose(); }
 });

it.each(playback_cases.filter(([family, route]) => family === "laser" && route === "job.yaml"))(
 "%s %s on %s keeps the progress value and bar on the same validated percent",
 async (family, route, _id, process, display) => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...display}});
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
   capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: {state: "running", path: "/sd/fixture.gcode"}, interface_profile: process_profile(process),
  };
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const loaded = await load_controller_screen(driver, family, entry_path(family, route), shared_playback);
   expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
   for (const [value, unit, validity, expected, compact_expected, visible] of [
    [0, "percent", "known", "0 %", "Progress 0%", true],
    [32.5, "percent", "known", "32.5 %", "Progress 32.5%", true],
    [100, "percent", "known", "100 %", "Progress 100%", true],
    [32.5, "percent", "stale", "Stale", "Progress stale", false],
    [32, "bytes", "known", "No reading", "No progress", false],
    [-1, "percent", "known", "No reading", "No progress", false],
    [101, "percent", "known", "No reading", "No progress", false],
   ] as const) {
    const timestamp = driver.now + 1;
    const next = {...snapshot, timestamp, job: {...snapshot.job,
     percent: {value, unit, validity, observed_at: timestamp}}};
    const effects = driver.send({kind: "machine_snapshot", snapshot: next});
    expect(effects.some(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toBe(false);
    let nodes = frame(effects).nodes;
    const bar = nodes.find(node => node.kind === "progress" && node.a11y.label === "Job progress");
    expect(Boolean(bar)).toBe(visible && display.height > 159);
    if (bar && bar.clip.height !== bar.bounds.height) {
     throw new Error(JSON.stringify(nodes.filter(node => /n6[34-6]/.test(node.id))
      .map(({id, kind, text, bounds, clip}) => ({id, kind, text, bounds, clip}))));
    }
    let reading = nodes.find(node => node.text === (display.height > 159 ? expected : compact_expected));
    if (!reading) throw new Error(JSON.stringify(nodes
     .map(({id, kind, text, bounds, clip}) => ({id, kind, text, bounds, clip}))));
    if (reading.clip.height < reading.bounds.height) {
     const dy = reading.bounds.y < reading.clip.y
      ? reading.bounds.y - reading.clip.y
      : reading.bounds.y + reading.bounds.height - reading.clip.y - reading.clip.height;
     const scroll = driver.send({kind: "input", event: {
      kind: "scroll", node_id: "n5", dx: 0, dy: Math.max(dy, 64),
      timestamp: driver.now + 1, source: "pointer", repeat: false,
     }});
     expect(scroll.some(effect => effect.kind === "machine_request")).toBe(false);
     nodes = frame(scroll).nodes;
     reading = nodes.find(node => node.text === (display.height > 159 ? expected : compact_expected));
    }
    expect(reading?.bounds.height).toBeGreaterThan(0);
    expect(reading?.clip).toEqual(reading?.bounds);
   }
   const missing = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp: driver.now + 1}});
   const nodes = frame(missing).nodes;
   expect(nodes.some(node => node.text === (display.height > 159 ? "No reading" : "No progress"))).toBe(true);
   expect(nodes.some(node => node.kind === "progress" && node.a11y.label === "Job progress")).toBe(false);
  } finally { driver.runtime.dispose(); }
 },
);

it.each(cases)("%s %s on %s reports %s delivery", async (family, route, _id, action, process, display) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, ...display } });
 const observed = action === "Pause" ? "running" : "paused";
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: action === "Pause" ? "Run" : "Hold:0", timestamp: 1000,
  capabilities: { "job.pause": true, "job.resume": true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: observed, path: "/sd/fixture.gcode" }, alarms: [],
  interface_profile: process_profile(process),
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const initial = frame(await load_controller_screen(driver, family, entry_path(family, route), shared_playback));
  if (observed === "running") expect(initial.nodes.find(node => node.id === "playback_request_feedback")?.text).toBe("File position · No reading");
  if (route === "run-printer.yaml" && observed === "running") {
   expect(initial.nodes.some(node => node.text === "Layer")).toBe(true);
   expect(initial.nodes.some(node => node.text === snapshot.job.path)).toBe(true);
  }
  // The wide rail and short row have distinct authored Resume IDs.
  const wide = family === "universal-large" && display.width >= 700;
  const short = display.height <= 159;
  const resume_id = route === "job.yaml"
   ? (wide ? "n74" : short ? "n57" : "n58")
   : (wide ? "n72" : short ? "n55" : "n56");
  const control_id = action === "Pause" ? "operator_pause" : resume_id;
  const control = initial.nodes.find(node => node.id === control_id && node.interaction.enabled);
  expect(control?.a11y.label).toBe(action);
  if (!control) throw new Error(`Missing enabled ${action} action`);
  if (family === "laser" && route === "job.yaml" && short) {
   expect(control.clip).toEqual(control.bounds);
   const detail_area = initial.nodes.find(node => node.id === "n5");
   expect(detail_area?.a11y.label).toBe("Job details");
   const tune = initial.nodes.find(node => node.text === "Tune");
   if (!tune) throw new Error("Missing the Tune action in the scrollable job details");
   if (tune.clip.height < tune.bounds.height) {
    const dy = tune.bounds.y < tune.clip.y
     ? tune.bounds.y - tune.clip.y
     : tune.bounds.y + tune.bounds.height - tune.clip.y - tune.clip.height;
    const scroll = driver.send({kind: "input", event: {
     kind: "scroll", node_id: "n5", dx: 0, dy: Math.max(dy, 64),
     timestamp: driver.now + 1, source: "pointer", repeat: false,
    }});
    expect(scroll.some(effect => effect.kind === "machine_request")).toBe(false);
    const revealed_tune = frame(scroll).nodes.find(node => node.id === tune.id);
    expect(revealed_tune?.clip).toEqual(revealed_tune?.bounds);
   }
  }
  const other = action === "Pause" ? "Resume" : "Pause";
  expect(initial.nodes.some(node=>node.a11y.label===other)).toBe(false);
  const held = frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,machine_state:"Hold:1",timestamp:1001}}));
  expect(held.nodes.some(node=>node.text===(action==="Pause"?"Feed hold · file active":"Feed hold · file paused"))).toBe(true);
  expect(held.nodes.some(node=>node.a11y.label===other)).toBe(false);
  expect(held.nodes.find(node=>node.id===control_id)?.interaction.enabled).toBe(true);
  const transition = frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:1002,
   job:{...snapshot.job,state:action==="Pause"?"pause_requested":"resume_requested"}}}));
  expect(transition.nodes.some(node=>node.a11y.label===other)).toBe(false);
  expect(transition.nodes.find(node=>node.id===control_id)?.interaction.enabled).toBe(false);
  driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:1003}});
  const submit = () => {
   driver.send({ kind: "input", event: { kind: "focus", node_id: control.id, timestamp: driver.now + 1, source: "button", repeat: false } });
   const effects = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
   const requests = effects.filter(effect => effect.kind === "machine_request");
   expect(requests.map(effect => effect.intent.kind)).toEqual([action === "Pause" ? "job_pause" : "job_resume"]);
   return { effects, key: requests[0]!.key };
  };
  const first = submit();
  expect_visible_feedback(frame(first.effects), `${action} · sending`);
  const denied = frame(driver.send({
   kind: "machine_completed", key: first.key, delivery_state: "not_sent",
   result: { ok: false, error: { code: "permission_denied", message: "Synthetic refusal", retryable: false } },
  }));
  expect_visible_feedback(denied, `${action} not sent`);
  const second = submit();
  const uncertain = frame(driver.send({
   kind: "machine_completed", key: second.key, delivery_state: "outcome_unknown",
   result: { ok: false, error: { code: "timeout", message: "Synthetic reply loss", retryable: false } },
  }));
  expect_visible_feedback(uncertain, `${action} not confirmed`);
  const third = submit();
  const accepted = frame(driver.send({
   kind: "machine_completed", key: third.key, delivery_state: "acknowledged", result: { ok: true, value: null },
  }));
  expect_visible_feedback(accepted, `${action} requested · awaiting confirmation`);
  expect(accepted.nodes.some(node => node.text?.toLowerCase() === observed)).toBe(true);
  const offline = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, connection_state: "disconnected", machine_state: "unknown",
  } });
  expect(offline.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  expect(frame(offline).nodes.some(node => node.a11y.label === "Retry connection")).toBe(true);
  {
   const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 0 } });
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   const unavailable = frame(effects);
   const heading = unavailable.nodes.find(node => node.text === "Waiting for job status");
   if (!heading) throw new Error("Missing the unavailable job heading");
   let revealed = unavailable;
   if (heading.clip.height < heading.bounds.height) {
    // At the smallest size the heading can sit at the edge of the job scroller.
    const dy = heading.bounds.y < heading.clip.y ? -heading.bounds.height : heading.bounds.height;
    const scrolled = driver.send({ kind: "input", event: {
     kind: "scroll", node_id: heading.id, dx: 0, dy, timestamp: driver.now + 1, source: "pointer", repeat: false,
    } });
    expect(scrolled.some(effect => effect.kind === "machine_request")).toBe(false);
    revealed = frame(scrolled);
   }
   expect_visible_feedback(revealed, "Waiting for job status");
   expect(unavailable.nodes.some(node => node.kind === "button" &&
    node.a11y.label === "Refresh observations" && node.interaction.enabled)).toBe(true);
   expect(unavailable.nodes.some(node => node.kind === "button" &&
    ["Pause", "Resume"].includes(node.a11y.label ?? "") && node.interaction.enabled)).toBe(false);
  }
  const restored = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 1001 } }));
  expect(restored.nodes.some(node => node.a11y.label === action && node.interaction.enabled)).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["Back", "Return to job"])("keeps refresh pending through recovery and %s until retry is permitted", async (exit) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button" });
 const unknown: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Unknown", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
  job: { state: "unknown" }, interface_profile: process_profile("cnc"),
 };
 const input = (event: { kind: "focus"; node_id: string } | { kind: "activate" }) =>
  driver.send({ kind: "input", event: { ...event, timestamp: driver.now + 1, source: "button", repeat: false } });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: unknown });
  const initial = frame(await load_controller_screen(driver, "cnc", "job.yaml", shared_playback));
  const control = initial.nodes.find(node => node.a11y.label === "Refresh observations");
  if (!control) throw new Error("Missing observation refresh action");
  const submit = () => {
   input({ kind: "focus", node_id: control.id });
   const effects = input({ kind: "activate" });
   const requests = effects.filter(effect => effect.kind === "machine_request");
   expect(requests.map(effect => effect.intent.kind)).toEqual(["refresh_status"]);
   return { effects, key: requests[0]!.key };
  };
  const first = submit();
  expect(input({ kind: "activate" }).some(effect => effect.kind === "machine_request")).toBe(false);
  expect_visible_feedback(frame(first.effects), "Checking job state…");
  const guidance = frame(first.effects).nodes.find(node => node.a11y.label === "Job recovery");
  if (!guidance) throw new Error("Missing recovery guidance");
  input({ kind: "focus", node_id: guidance.id });
  const guide_read = input({ kind: "activate" }).find(effect => effect.kind === "read_content");
  if (!guide_read) throw new Error("Missing recovery guide read");
  const shared_recovery = "shared/machine-v1/jobs/recovery.yaml";
  expect(["job-recovery.yaml", shared_recovery]).toContain(guide_read.path);
  const guide_effects = await load_authored_screen(driver, guide_read, shared_recovery);
  expect(guide_effects.some(effect => effect.kind === "cancel")).toBe(false);
  const guide = frame(guide_effects);
  const refusal = driver.send({
   kind: "machine_completed", key: first.key, delivery_state: "not_sent",
   result: { ok: false, error: { code: "permission_denied", message: "Synthetic refusal", retryable: false } },
  });
  const visible = refusal.some(effect => effect.kind === "render") ? frame(refusal) : guide;
  expect(visible.screen_instance_id).toBe(guide.screen_instance_id);
  expect(visible.nodes.some(node => node.text === "Refresh not sent")).toBe(false);
  const back = visible.nodes.find(node => node.text === exit && node.kind === "button");
  if (!back) throw new Error(`Missing recovery guide action ${exit}`);
  input({ kind: "focus", node_id: back.id });
  const denied = frame(input({ kind: "activate" }));
  expect(denied.screen_instance_id).toBe(initial.screen_instance_id);
  expect(denied.focus_id).toBe(guidance.id);
  expect_visible_feedback(denied, "Refresh not sent");
  const retry = submit();
  expect(retry.key).not.toEqual(first.key);
  const offline = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...unknown, connection_state: "disconnected" } }));
  const acknowledged = driver.send({
   kind: "machine_completed", key: retry.key, delivery_state: "acknowledged", result: { ok: true, value: null },
  });
  const disconnected = acknowledged.some(effect => effect.kind === "render") ? frame(acknowledged) : offline;
  expect(disconnected.nodes.some(node => node.a11y.label === "Retry connection")).toBe(true);
  expect(disconnected.nodes.some(node => node.text === "No job running")).toBe(false);
  const idle = frame(driver.send({ kind: "machine_snapshot", snapshot: {
   ...unknown, timestamp: 1001, machine_state: "Idle", job: { state: "idle" },
  } }));
  expect(idle.nodes.some(node => node.text === "No job running")).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});

it("keeps the laser empty-job action separate from unknown job status on every display", async () => {
 const idle: MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},
  axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],interface_profile:process_profile("laser"),
 };
 for(const display of displays){
  const driver=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,...display}});
  try{
   driver.send({kind:"machine_snapshot",snapshot:idle});
   const opened=await load_controller_screen(driver,"laser","job.yaml",shared_playback);
   expect(opened.some(effect=>effect.kind==="machine_request")).toBe(false);
   let view=frame(opened);
   expect(view.nodes.some(node=>node.text==="No job running")).toBe(true);
   const choose=view.nodes.find(node=>node.kind==="button"&&node.text==="Choose file");
   if(!choose)throw new Error(`${display.width}×${display.height}: missing Choose file`);
   expect(choose.interaction.enabled).toBe(true);
   if(choose.clip.height!==choose.bounds.height)throw new Error(`${display.width}×${display.height}: Choose file clips to ${choose.clip.height} of ${choose.bounds.height} px`);
   const unknown=frame(driver.send({kind:"machine_snapshot",snapshot:{...idle,timestamp:1001,machine_state:"Idle",job:{state:"unknown"}}}));
   expect(unknown.nodes.some(node=>node.text==="No job running")).toBe(false);
   expect(unknown.nodes.some(node=>node.text==="Job status unavailable")).toBe(true);
   const refresh=unknown.nodes.find(node=>node.a11y.label==="Refresh observations");
   if(!refresh)throw new Error(`${display.width}×${display.height}: missing Refresh observations`);
   expect(refresh.interaction.enabled).toBe(true);
   expect(refresh.clip).toEqual(refresh.bounds);
   view=frame(driver.send({kind:"machine_snapshot",snapshot:{...idle,timestamp:1002}}));
   const action=view.nodes.find(node=>node.kind==="button"&&node.text==="Choose file");
   if(!action)throw new Error(`${display.width}×${display.height}: missing idle file action`);
   driver.send({kind:"input",event:{kind:"focus",node_id:action.id,source:"button",timestamp:driver.now+1,repeat:false}});
   const activated=driver.send({kind:"input",event:{kind:"activate",node_id:action.id,source:"button",timestamp:driver.now+1,repeat:false}});
   expect(activated.some(effect=>effect.kind==="machine_request")).toBe(false);
   const read=activated.find(effect=>effect.kind==="read_content");
   expect(read?.path).toBe("shared/machine-v1/jobs/file-browser.yaml");
   if(read?.kind==="read_content")expect(read.screen_arguments).toEqual({file_mode:"pick"});
  }finally{driver.runtime.dispose();}
 }
});

it.each(["job.yaml", "run-cnc.yaml"])("keeps the original Pause tap safe while sending on %s", async route => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 800, height: 480 } });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: {
   session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
   capabilities: { "job.pause": true, "job.cancel": true }, axes: {}, outputs: {}, temperatures: {},
   job: { state: "running", path: "/sd/fixture.nc" }, alarms: [], interface_profile: process_profile("cnc"),
  } });
  const initial = frame(await load_controller_screen(driver, "cnc", route, shared_playback));
  const pause = initial.nodes.find(node => node.id === "operator_pause" && node.interaction.enabled);
  if (!pause || !pause.clip.height) throw new Error("Pause is outside the visible panel");
  const x = pause.clip.x + pause.clip.width / 2;
  const y = pause.clip.y + pause.clip.height / 2;
  const tap = () => (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
   kind: "input", event: { kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false },
  }));
  const first = tap();
  const requests = first.filter(effect => effect.kind === "machine_request");
  expect(requests.map(effect => effect.intent.kind)).toEqual(["job_pause"]);
  const pending = frame(first.slice().reverse());
  expect_visible_feedback(pending, "Pause · sending");
  for (const target of initial.nodes.filter(node => node.id === pause.id || node.id === (route === "job.yaml" ? "n59" : "n65"))) {
   expect(pending.nodes.find(node => node.id === target.id)?.clip).toEqual(target.clip);
  }
  expect(tap().filter(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toEqual([]);
  const accepted = frame(driver.send({
   kind: "machine_completed", key: requests[0]!.key, delivery_state: "acknowledged", result: { ok: true, value: null },
  }));
  expect(accepted.nodes.find(node => node.id === pause.id)?.clip).toEqual(pause.clip);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["job.yaml", "run-cnc.yaml"])("drops a press and a late Pause reply across file replacement on %s", async route => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 800, height: 480 } });
 try {
  const report = (path: string, timestamp: number) => driver.send({ kind: "machine_snapshot", snapshot: {
   session_id: 1, connection_state: "connected", machine_state: "Run", timestamp,
   capabilities: { "job.pause": true, "job.cancel": true }, axes: {}, outputs: {}, temperatures: {},
   job: { state: "running", path }, alarms: [], interface_profile: process_profile("cnc"),
  } });
  report("/sd/one.nc", 1000);
  const initial = frame(await load_controller_screen(driver, "cnc", route, shared_playback));
  const pause = initial.nodes.find(node => node.id === "operator_pause");
  if (!pause?.clip.height) throw new Error("Missing Pause target");
  const { x, y, width, height } = pause.clip;
  const touch = (kind: "pointer_down" | "pointer_up") => driver.send({
   kind: "input", event: { kind, id: 1, x: x + width / 2, y: y + height / 2, source: "touch", timestamp: driver.now + 1, repeat: false },
  });
  touch("pointer_down");
  report("/sd/two.nc", 1001);
  expect(touch("pointer_up").filter(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toEqual([]);
  touch("pointer_down");
  report("/sd/two.nc", 1002);
  const requests = touch("pointer_up").filter(effect => effect.kind === "machine_request");
  expect(requests.map(effect => effect.intent.kind)).toEqual(["job_pause"]);
  const replacement = frame(report("/sd/one.nc", 1003));
  expect(replacement.nodes.find(node => node.id === pause.id)?.interaction.enabled).toBe(true);
  const late = driver.send({kind:"machine_completed",key:requests[0]!.key,delivery_state:"acknowledged",result:{ok:true,value:null}});
  expect(late.some(effect => effect.kind === "machine_request")).toBe(false);
  const final = late.some(effect => effect.kind === "render") ? frame(late) : replacement;
  expect(final.nodes.some(node => node.text?.includes("Pause requested"))).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(playback_cases)("%s %s on %s labels a reported filename without granting Resume", async (family,route,_id,process,viewport) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY, viewport});
 const snapshot: MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Hold:0",timestamp:1000,
  capabilities:{"job.pause":true,"job.resume":true,"job.cancel":true},axes:{},outputs:{},temperatures:{},alarms:[],
  job:{state:"running",reported_name:"/sd/external.nc",elapsed_s:{value:60,unit:"second",observed_at:1000,validity:"known"}},
  interface_profile:process_profile(process),
 };
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const initial = frame(await load_controller_screen(driver,family,entry_path(family,route),shared_playback));
  expect(initial.nodes.some(node=>node.text==="Reported · /sd/external.nc")).toBe(true);
  expect(initial.nodes.some(node=>node.a11y.label==="Resume")).toBe(false);
  const stale = driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:2000,
   job:{state:"paused",reported_name:"/sd/external.nc",elapsed_s:{value:60,unit:"second",observed_at:1000,validity:"stale"}}}});
  expect(stale.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(frame(stale).nodes.some(node=>node.text==="Last report · /sd/external.nc")).toBe(true);
  expect(frame(stale).nodes.some(node=>node.a11y.label==="Resume"&&node.interaction.enabled)).toBe(false);
 } finally { driver.runtime.dispose(); }
});

for (const family of ["cnc", "printer", "laser"] as const) {
 for (const route of ["job.yaml", `run-${family}.yaml`]) {
  it.each([[800,480,"rect"],[360,360,"round"],[240,240,"rect"],[256,144,"rect"],
           [480,200,"rect"],[640,172,"rect"],[320,320,"rect"]] as const)(
   `Pi ${family} ${route} preserves Pause uncertainty across reconnect at %i × %i %s`, async (width,height,shape) => {
    const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi:true},
     viewport: {...config().viewport,width,height,shape}});
    const snapshot: MachineSnapshot = {
     session_id:1,connection_state:"connected",machine_state:"Run",timestamp:1000,
     capabilities:{"job.pause":true},axes:{},outputs:{},temperatures:{},alarms:[],
     job:{state:"running",path:"/sd/fixture.gcode"},interface_profile:process_profile(family),
    };
    try {
     driver.send({kind:"machine_snapshot",snapshot});
     await load_controller_screen(driver,family,route,shared_playback);
     const uncertain = driver.send({kind:"host_root_changed",root:"live",
      value:{pause_request_result:{ok:false,delivery:"outcome_unknown"}}});
     expect_visible_feedback(frame(uncertain),"Pause outcome unknown");
     const lost = driver.send({kind:"machine_snapshot",snapshot:{...snapshot,connection_state:"disconnected"}});
     expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
     const restored = driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:2000,
      machine_state:"Idle",job:{...snapshot.job,state:"paused"}}});
     expect_visible_feedback(frame(restored),"Pause outcome unknown");
     expect([...uncertain,...lost,...restored].some(e=>e.kind==="machine_request")).toBe(false);
    } finally { driver.runtime.dispose(); }
   });
 }
}
