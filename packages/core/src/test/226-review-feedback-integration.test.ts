import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type CoreEffect, type InputEvent, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, screen } from "./runtime_helpers";

const idle: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 0,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
};

async function load(driver: Driver, effects: readonly CoreEffect[]) {
 const request = effects.find(effect => effect.kind === "read_content");
 if (!request) throw new Error("Missing authored screen request");
 return deliver_authored(driver, request);
}

function input(driver: Driver, event: InputEvent) {
 return driver.send({ kind: "input", event: { ...event, timestamp: driver.now + 1 } });
}

it("offers the fan list when several fans are mapped", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: {
   ...idle, capabilities: { set_output: true },
   interface_profile: {
    status: "ready", source: "fixture", printer: true, cnc: false, laser: false, plotter: false, lathe: false,
    extruder: true, heated_bed: false, spindle: false, probe: false, fan: true,
    hotend_output: "", bed_output: "", fan_output: "fan", spindle_output: "",
    hotend_unit: "", bed_unit: "", fan_unit: "pwm", spindle_unit: "",
    devices: ["fan", "fan2", "fan3"].map(id => ({ kind: "fan", id, label: id, unit: "pwm", role: "", controllable: true })), tool_count: 1, unmapped_count: 0,
   },
  } });
  const tune = frame(await load(driver, driver.send({ kind: "start", entry_screen: "tune.yaml", interface_id: "marlin" })));
  // Each row's own command is covered by 096-multi-hardware-screens; here: the way into the list.
  expect(tune.nodes.some(node => node.id === "tune_fans_link")).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["connected", "disconnected"] as const)("reads axis status once per second while %s with a supported query", async connection_state => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: {
   ...idle, connection_state, capabilities: { "query.status": connection_state === "connected" },
  } });
  await load(driver, driver.send({ kind: "start", entry_screen: "shared/machine-v1/information/observe-axis.yaml", interface_id: "prusa" }));
  const queries = (elapsed: number) => driver.send({ kind: "tick" }, elapsed)
   .filter(effect => effect.kind === "machine_request" && effect.intent.kind === "query" && effect.intent.query_kind === "status");
  expect(queries(999)).toHaveLength(0);
  expect(queries(1)).toHaveLength(connection_state === "connected" ? 1 : 0);
  expect(queries(1000)).toHaveLength(connection_state === "connected" ? 1 : 0);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["x", "y", "z", "a", "b", "c"])("keeps the selected %s observation separate from every other mapped axis", async axis => {
 const letters = ["x", "y", "z", "a", "b", "c"];
 const mapped = Object.fromEntries(letters.map(letter => [letter.toUpperCase(), "motor_" + letter]));
 const readings = (base: number) => Object.fromEntries(letters.map((letter, index) => ["motor_" + letter,
  {value: base + index, unit: "mm", validity: "known" as const, observed_at: 1000}]));
 for (const [width, height] of [[800, 480], [320, 240], [172, 640], [240, 240], [360, 360], [640, 144], [256, 144], [640, 172]] as const) {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport,
   width, height, shape: width === height ? "round" : "rect"}});
  try {
   driver.load(screen("caller", [{kind: "button", id: "observe", text: "Open", events: {activate: [
    {kind: "navigate", mode: "push", target: "shared/machine-v1/information/observe-axis.yaml", arguments: {axis}}
   ]}}]));
   driver.send({kind: "machine_snapshot", snapshot: {...idle, timestamp: 1000, configured_axes: mapped,
    homed: {["motor_" + axis]: "known_homed"}, endstops: {[axis.toUpperCase()]: "triggered"},
    axes: readings(10), machine_axes: readings(20), work_axes: readings(30)}});
   input(driver, {kind: "focus", node_id: "observe", source: "platform", repeat: false, timestamp: driver.now + 1});
   const opened = await load(driver, input(driver, {kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}));
   expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
   const texts = frame(opened).nodes.map(node => node.text);
   const titles = texts.filter(value => value && /^[XYZABC] (observations|readings)$/.test(value));
   expect(titles.length).toBeGreaterThan(0);
   expect(titles.every(value => value?.startsWith(axis.toUpperCase() + " "))).toBe(true);
   expect(texts).toContain("Referenced");
   expect(texts).toContain("triggered");
   for (const base of [10, 20, 30]) {
    expect(texts.some(value => value?.startsWith(String(base + letters.indexOf(axis)) + " mm"))).toBe(true);
   }
   const slot = "motor_" + axis;
   const logical = axis.toUpperCase();
   const min = logical + "_min";
   const max = logical + "_max";
   const split = {[min]: "open", [max]: "triggered"} as const;
   const reports: [NonNullable<MachineSnapshot["endstops"]>, string, string][] = [
    [split, "Min open", "Max triggered"],
    [{[min]: "triggered", [max]: "open"}, "Min triggered", "Max open"],
    [{[min]: "triggered", [max]: "triggered"}, "Endstops", "Both triggered"],
    [{[min]: "open"}, "Endstops", "Min open"],
    [{[min]: "unknown", [max]: "open"}, "Endstops", "Max open"],
    [{[min]: "unknown", [max]: "unknown"}, "Endstops", "Not reported"],
    [{...split, [slot]: "triggered"}, "Endstops", "triggered"],
    [{...split, [slot]: "triggered", [logical]: "open"}, "Endstops", "open"],
   ];
   for (const [index, [endstops, first, second]] of reports.entries()) {
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...idle, timestamp: 1100 + index,
     configured_axes: mapped, axes: readings(10), endstops}});
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    const nodes = frame(effects).nodes;
    const ids = height < 160 ? ["n23.text", "n24.text"] : ["n24.text", "n25.text"];
    expect(ids.map(id => nodes.find(node => node.id === id)?.text), axis + " " + width + "x" + height).toEqual([first, second]);
   }
   const stale = frame(driver.send({kind: "machine_snapshot", snapshot: {...idle, timestamp: 2000, configured_axes: mapped,
    axes: {...readings(10), [slot]: {value: 99, unit: "mm", validity: "stale", observed_at: 1000}},
    machine_axes: {}, work_axes: {}}}));
   expect(stale.nodes.some(node => node.id.startsWith("position_stale"))).toBe(true);
   expect(stale.nodes.filter(node => node.text === "No reading")).toHaveLength(2);
   expect(stale.nodes.some(node => node.text?.includes(" mm"))).toBe(false);
   const other_axes = readings(10);
   delete other_axes[slot];
   const missing = frame(driver.send({kind: "machine_snapshot", snapshot: {...idle, timestamp: 3000,
    configured_axes: mapped, axes: other_axes}}));
   expect(missing.nodes.some(node => node.text === "Axis not available")).toBe(true);
   expect(missing.nodes.some(node => node.text?.includes(" mm"))).toBe(false);
  } finally { driver.runtime.dispose(); }
 }
});
