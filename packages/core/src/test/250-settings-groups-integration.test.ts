// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-large"];

it.each(["home.yaml", "motion.yaml", "settings.yaml", "jobs.yaml", "job.yaml"])(
 "%s keeps workspace links in place when a running estimate expires", async path => {
  const viewport = {...config().viewport, width: 800, height: 480, shape: "rect" as const};
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport, controls: "two_button"});
  const elapsed = {value: 359999, unit: "second", validity: "known", observed_at: 1000} as const;
  const remaining = {...elapsed, value: 3909};
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
   capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: {state: "running", path: "/sd/plates/part-number-315-bracket-finish.gcode", elapsed_s: elapsed,
    remaining_s: remaining, percent: {...elapsed, unit: "percent", value: 32.75}},
  };
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const view = frame(await load_controller_screen(driver, "universal-large", path, path));
   const rail = view.nodes.find(n => n.id === "workspace_divider");
   if (!rail) throw Error("Missing workspace rail");
   expect(rail.bounds.width).toBe(260);
   const links = view.nodes.filter(n => n.id.endsWith(".destination") &&
    n.bounds.x === rail.bounds.x && n.bounds.width === rail.bounds.width && n.bounds.y >= rail.bounds.y);
   expect(links.map(n => n.a11y.label)).toEqual(["Job", "Coordinates", "Motion", "Settings"]);
   for (const link of links) expect(link.clip).toEqual(link.bounds);
   expect(view.nodes.find(n => n.id === "rail_countdown.time_clock")?.text).toBe("1:05:09");
   expect(view.nodes.find(n => n.id === "rail_countdown.elapsed")?.text).toBe("Elapsed 99:59:59");
   const readout = view.nodes.find(n => n.id === "rail_progress_readout");
   const bar = view.nodes.find(n => n.kind === "progress" && n.bounds.x < 260);
   if (!readout || !bar) throw Error("Missing progress beside the running estimate");
   const value = view.nodes.find(n => n.id + "-progress" === bar.id);
   if (!value) throw Error("Missing job percentage");
   expect(value.text).toBe("32.75%");
   expect(value.clip).toEqual(value.bounds);
   expect(bar.clip).toEqual(bar.bounds);
   expect(bar.bounds.width).toBe(readout.bounds.width);
   for (const job of [
    {...snapshot.job, state: "paused"},
    {...snapshot.job, remaining_s: {...remaining, validity: "stale"}},
    {...snapshot.job, remaining_s: {...remaining, unit: "mm"}},
    {...snapshot.job, elapsed_s: {...elapsed, value: -1}},
   ] as const) {
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, job, timestamp: driver.now + 1}});
    expect(effects.some(e => e.kind === "machine_request")).toBe(false);
    const changed = frame(effects);
    expect(changed.nodes.some(n => n.id === "rail_countdown")).toBe(false);
    const expanded = changed.nodes.find(n => n.id === bar.id);
    const percent = changed.nodes.find(n => n.id === value.id);
    if (!expanded || !percent) throw Error("Lost progress when the clock disappeared");
    expect(expanded.bounds.width).toBeGreaterThan(bar.bounds.width);
    expect(expanded.clip).toEqual(expanded.bounds);
    expect(percent.text).toBe("32.75%");
    expect(percent.clip).toEqual(percent.bounds);
    expect(percent.bounds.x + percent.bounds.width).toBeCloseTo(expanded.bounds.x + expanded.bounds.width, 1);
    expect(percent.text_align).toBe("end");
    for (const link of links) expect(changed.nodes.find(n => n.id === link.id)?.bounds).toEqual(link.bounds);
   }
   for (const [amount, validity, unit, expected, show_bar] of [
    [0, "known", "percent", "0%", true], [100, "known", "percent", "100%", true],
    [-1, "known", "percent", "No reading", false], [101, "known", "percent", "No reading", false],
    [32.75, "stale", "percent", "Stale", false], [42, "known", "byte", "No reading", false],
    [null, "known", "percent", "No reading", false],
   ] as const) {
    const percent = {...elapsed, unit, value: amount, validity};
    const effects = driver.send({kind: "machine_snapshot", snapshot: {
     ...snapshot, timestamp: driver.now + 1, job: {...snapshot.job, percent},
    }});
    expect(effects.some(e => e.kind === "machine_request")).toBe(false);
    const updated = frame(effects);
    expect(updated.nodes.find(n => n.id === value.id)?.text).toBe(expected);
    expect(updated.nodes.some(n => n.id === bar.id)).toBe(show_bar);
    for (const link of links) expect(updated.nodes.find(n => n.id === link.id)?.bounds).toEqual(link.bounds);
   }
   const target = links.find(n => n.a11y.label === (path === "settings.yaml" ? "Job" : "Settings"))!;
   driver.send({kind: "input", event: {kind: "focus", node_id: target.id, source: "button", timestamp: driver.now + 1, repeat: false}});
   const opened = driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
   expect(opened.find(e => e.kind === "read_content")?.path).toBe(path === "settings.yaml" ? "job.yaml" : "settings.yaml");
   expect(opened.some(e => e.kind === "machine_request")).toBe(false);
  } finally { driver.runtime.dispose(); }
 });

it.each(families)("%s reveals Diagnostics through physical focus and keeps the link after resizing", async family => {
 const viewport = { ...config().viewport, width: 700, height: 400, shape: "rect" as const };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: { state: "idle" },
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  let view = frame(await load_controller_screen(driver, family, "settings.yaml", "settings.yaml"));
  const health = view.nodes.find(n => n.a11y.label === "Machine health");
  const diagnostics = view.nodes.find(n => n.a11y.label === "Diagnostics");
  if (!health || !diagnostics) throw Error("Missing Settings links");
  expect(diagnostics.clip.height).toBeLessThan(diagnostics.bounds.height);
  driver.send({ kind: "input", event: { kind: "focus", node_id: health.id,
   source: "button", timestamp: driver.now + 1, repeat: false } });
  for (let i = 0; i < 20 && view.focus_id !== diagnostics.id; i++) {
   view = frame(driver.send({ kind: "input", event: { kind: "focus_next",
    source: "button", timestamp: driver.now + 1, repeat: false } }));
  }
  expect(view.focus_id).toBe(diagnostics.id);
  expect(view.nodes.find(n => n.id === diagnostics.id)?.clip.height).toBe(48);
  view = frame(driver.send({ kind: "viewport_changed", viewport: { ...viewport, width: 800, height: 480 } }));
  expect(view.focus_id).toBe(diagnostics.id);
  const link = view.nodes.find(n => n.id === diagnostics.id);
  if (!link) throw Error("Lost Diagnostics after resizing");
  expect(link.clip.height).toBe(48);
  const x = link.clip.x + link.clip.width / 2;
  const y = link.clip.y + link.clip.height / 2;
  const effects = (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
   kind: "input", event: { kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false },
  }));
  expect(effects.some(e => e.kind === "machine_request")).toBe(false);
  const request = effects.find(e => e.kind === "read_content");
  expect(request?.path).toMatch(/(?:diagnostics|diagnostics\/overview)\.yaml$/);
 } finally {
  driver.runtime.dispose();
 }
});
