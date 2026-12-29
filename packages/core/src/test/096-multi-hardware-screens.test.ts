import { afterEach, describe, expect, it } from "bun:test";
import { registry } from "./components_helpers.ts";
import { config, Driver, frame } from "./runtime_helpers.ts";

const set = new URL("../../../../examples/interface-sets/universal-large/", import.meta.url);
const drivers = new Set<Driver>();

afterEach(() => {
 for (const driver of drivers) driver.runtime.dispose();
 drivers.clear();
});

/** Open one shipped screen and feed it a machine with the given host-mapped devices. */
async function open(screen: string, devices: Record<string, unknown>[], extra: Record<string, unknown> = {}, outputs: Record<string, unknown> = {}, root: URL = set, job = "idle", axes: Record<string, unknown> = {}, viewport: Record<string, unknown> = { width: 800, height: 480, shape: "rect", density: 1, orientation: "landscape" }) {
 const driver = new Driver({ registry, viewport: viewport as never });
 drivers.add(driver);
 const started = driver.send({ kind: "start", interface_id: "test", entry_screen: `${screen}.yaml` });
 const read = started.find(effect => effect.kind === "read_content");
 if (read?.kind !== "read_content") throw new Error("no content read");
 const loaded = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: await Bun.file(new URL(`${screen}.yaml`, root)).bytes() });
 const snapshot = { session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1, capabilities: { set_output: true, tool: true }, axes, outputs, temperatures: {}, targets: {}, job: { state: job }, alarms: [], tool: { value: 0, validity: "known", observed_at: 1 },
  interface_profile: { status: "ready", source: "/sd/config", printer: true, extruder: true, fan: true, tool_count: 1, unmapped_count: 0, devices, ...extra } };
 const effects = driver.send({ kind: "machine_snapshot", snapshot: snapshot as never });
 const problems = [...loaded, ...effects].flatMap(effect => effect.kind === "diagnostic" ? [effect.error.message] : []);
 expect(problems).toEqual([]);
 return { driver, nodes: frame(effects).nodes, snapshot };
}
const fan = (index: number) => ({ kind: "fan", id: `fan${index}`, label: `Fan ${index}`, unit: "pwm", role: "", controllable: true });
const ids = (nodes: readonly { id: string }[], prefix: string) => nodes.filter(node => new RegExp(`^${prefix}_\\d+$`).test(node.id));

/** Tap the actual fan button and collect every command the simulated driver emits. */
function tapFan(driver: Driver, nodes: ReturnType<typeof frame>["nodes"], index: number) {
 const button = nodes.find(node => node.id === `fan_control_${index}`);
 if (!button) throw new Error(`Missing fan control ${index}`);
 const { x, y, width, height } = button.bounds;
 return (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({ kind: "input",
  event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x: x + width / 2, y: y + height / 2 } }))
  .flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []);
}

describe("screens adapt to the number of devices", () => {
 it.each(["fan", "switch"])("should keep a stale %s reading from authorizing a full-output command", async kind => {
  const unit = kind === "fan" ? "pwm" : "switch";
  const devices = [0, 1].map(index => ({ ...fan(index), kind, unit, controllable: index === 1 }));
  const reading = { value: 1, unit, validity: "stale", observed_at: 1 };
  const { driver, nodes, snapshot } = await open(kind === "fan" ? "fans" : "switches", devices, {}, { fan0: reading, fan1: reading });
  expect(ids(nodes, kind + "_switch")).toHaveLength(0);
  expect(nodes.filter(node => node.text === "Stale")).toHaveLength(2);
  for (const index of [0, 1]) {
   const off = nodes.find(node => node.id === (kind === "fan" ? "fan_control_" : "switch_off_") + index);
   if (!off) throw new Error("Missing explicit Off action");
   if (kind === "fan") expect(off.text).toBe("Set off");
   const { x, y, width, height } = off.bounds;
   const sent = (["pointer_down", "pointer_up"] as const).flatMap(event => driver.send({ kind: "input",
    event: { kind: event, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x: x + width / 2, y: y + height / 2 } }))
    .flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []);
   expect(sent).toEqual(index ? [{ kind: "set_output", output_id: "fan1", unit, value: 0 }] : []);
  }
  const fresh = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 2,
   outputs: { fan0: reading, fan1: { ...reading, validity: "known", observed_at: 2 } } } as never }));
  if (kind === "fan") expect(fresh.nodes.find(node => node.id === "fan_control_1")?.text).toBe("Turn off");
  else expect(ids(fresh.nodes, "switch_switch").map(node => node.id)).toEqual(["switch_switch_1"]);
 });
 it("should hide switches until their readings are known and ranged", async () => {
  const device = { ...fan(0), kind: "switch", unit: "switch" };
  const cases = [
   [{ value: null, unit: "switch", validity: "unknown", observed_at: 1 }, "No reading"],
   [{ value: 0, unit: "pwm", validity: "known", observed_at: 1 }, "Unit mismatch"],
   [{ value: -1, unit: "switch", validity: "known", observed_at: 1 }, "Invalid reading"],
  ] as const;
  for (const [reading, reason] of cases) {
   const { driver, nodes, snapshot } = await open("switches", [device], {}, { fan0: reading });
   expect(nodes.some(node => node.id === "switch_switch_0")).toBe(false);
   expect(nodes.find(node => node.id === "switch_unavailable_0.label")?.text).toBe(reason);
   expect(nodes.some(node => node.id === "switch_off_0")).toBe(true);
   expect(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 2 } as never })
    .filter(effect => effect.kind === "machine_request")).toEqual([]);
  }
  for (const value of [0, 1]) {
   const { nodes } = await open("switches", [device], {}, { fan0: { value, unit: "switch", validity: "known", observed_at: 1 } });
   expect(nodes.some(node => node.id === "switch_switch_0")).toBe(true);
   expect(nodes.some(node => node.id === "switch_unavailable_0")).toBe(false);
   expect(nodes.some(node => node.id === "switch_off_0")).toBe(false);
  }
 });
 it("should announce unavailable output control without implying a refusal", async () => {
  const { driver, snapshot } = await open("switches", [ { ...fan(0), kind: "switch", unit: "switch" } ]);
  const effects = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: 2, capabilities: { set_output: false },
  } as never });
  expect(effects.filter(effect => effect.kind === "machine_request")).toEqual([]);
  const alert = frame(effects).nodes.find(node => node.id === "locked-set-output");
  expect(alert?.a11y.role).toBe("alert");
  expect(frame(effects).nodes.find(node => node.id === "locked-set-output.message")?.text).toBe("Output control unavailable");
 });
 it("should show one fan row per mapped fan, none for none, and at most 16", async () => {
  for (const count of [0, 1, 3, 40]) {
   const { nodes } = await open("fans", Array.from({ length: count }, (_, index) => fan(index)));
   const expected = Math.min(count, 16);
   expect(ids(nodes, "fan_row").length).toBe(expected);
   expect(ids(nodes, "fan_control").length).toBe(expected);
  }
 });
 it("should keep heater targets explicit across families and sizes", async () => {
  const viewports = [
   { width: 800, height: 480, shape: "rect", density: 1, orientation: "landscape" },
   { width: 500, height: 300, shape: "rect", density: 1, orientation: "landscape" },
   { width: 480, height: 200, shape: "rect", density: 1, orientation: "landscape" },
   { width: 320, height: 240, shape: "rect", density: 1, orientation: "landscape" },
   { width: 300, height: 240, shape: "rect", density: 1, orientation: "landscape" },
   { width: 320, height: 140, shape: "rect", density: 1, orientation: "landscape" },
   { width: 640, height: 172, shape: "rect", density: 1, orientation: "landscape" },
   { width: 360, height: 360, shape: "round", density: 1, orientation: "portrait" },
  ];
  const devices = [{ kind: "heater", id: "bed0", label: "Bed", role: "bed", unit: "celsius", controllable: true }];
  for await (const path of new Bun.Glob("*/heaters.yaml").scan(new URL("../", set).pathname)) {
   const [family] = path.split("/") as [string];
   for (const viewport of viewports) {
    const { driver, nodes, snapshot } = await open("heaters", devices, { heated_bed: true, bed_output: "bed0" }, {}, new URL(`../${family}/`, set), "idle", {}, viewport);
    expect(nodes.find(node => node.id === "heater_open_0")?.text).toBe("Bed");
    expect(nodes.find(node => node.id === "heater_temperature_status_0")?.text).toBe("No reading");
    expect(nodes.find(node => node.id === "heater_target_0")?.text).toContain("No target reading");
    const effects = driver.send({ kind: "machine_snapshot", snapshot: {
     ...snapshot,
     timestamp: 2,
     temperatures: { bed0: { value: 206.5, unit: "celsius", validity: "known", observed_at: 2 } },
     targets: { bed0: { value: 210, unit: "celsius", validity: "known", observed_at: 2 } },
    } as never });
    const current = frame(effects).nodes;
    expect(current.find(node => node.id === "heater_open_0")?.text).toBe("Bed");
    expect(current.find(node => node.id === "heater_temperature_0.value")?.text).toBe("207");
    expect(current.some(node => node.id === "heater_temperature_status_0")).toBe(false);
    expect(current.find(node => node.id === "heater_target_0")?.text).toContain("Target 210");
    expect(effects.filter(effect => effect.kind === "machine_request")).toEqual([]);
    const stale = frame(driver.send({ kind: "machine_snapshot", snapshot: {
     ...snapshot, timestamp: 3,
     temperatures: { bed0: { value: 206.5, unit: "celsius", validity: "known", observed_at: 3 } },
     targets: { bed0: { value: 210, unit: "celsius", validity: "stale", observed_at: 2 } },
    } as never })).nodes;
    expect(stale.find(node => node.id === "heater_target_0")?.text).toBe("Target stale");
   }
  }
 });
 it("should group each mapped fan and its controls in an outlined card in every interface set", async () => {
  for await (const path of new Bun.Glob("*/fans.yaml").scan(new URL("../", set).pathname)) {
   const [family] = path.split("/") as [string];
   const { nodes } = await open("fans", [fan(0), fan(1)], {}, {}, new URL(`../${family}/`, set));
   const rows = ids(nodes, "fan_row");
   expect(rows).toHaveLength(2);
   for (const row of rows) {
    const card = nodes.find(node => node.id === row.id);
    expect(card?.style.border_width ?? 0).toBeGreaterThan(0);
   }
   expect(nodes.some(node => node.id === "fan_name_0")).toBe(true);
   expect(nodes.some(node => node.id === "fan_control_1")).toBe(true);
  }
 });
 it("should group each mapped machine switch and its controls in an outlined card in every interface set", async () => {
  for await (const path of new Bun.Glob("*/switches.yaml").scan(new URL("../", set).pathname)) {
   const [family] = path.split("/") as [string];
   const switches = [0, 1].map(index => ({ ...fan(index), kind: "switch", unit: "switch" }));
   const outputs = { fan0: { value: 0, unit: "switch", validity: "known", observed_at: 1 },
    fan1: { value: 1, unit: "switch", validity: "known", observed_at: 1 } };
   const { nodes } = await open("switches", switches, {}, outputs, new URL(`../${family}/`, set));
   const rows = ids(nodes, "switch_row");
   expect(rows).toHaveLength(2);
   for (const row of rows) {
    const card = nodes.find(node => node.id === row.id);
    expect(card?.style.border_width ?? 0).toBeGreaterThan(0);
   }
   expect(nodes.some(node => node.id === "switch_name_0")).toBe(true);
   expect(nodes.some(node => node.id === "switch_switch_1")).toBe(true);
   expect(nodes.find(node => node.id === "switch_name_0")?.text).toBe("Fan 0");
   expect(nodes.find(node => node.id === "switch_switch_0.label")?.text).toBe("On/off");
   expect(nodes.find(node => node.id === "switch_switch_0")?.a11y.label).toBe("Switch on or off");
  }
 });
 it("should keep the wide settings groups named and noncollapsible across interface families", async () => {
  for (const family of ["cnc", "laser", "marlin", "plotter", "prusa"]) {
   const { nodes } = await open("settings", [], {}, {}, new URL(`../${family}/`, set));
   for (const [id, label] of [["panel_links", "Panel and connection"], ["machine_links", "Machine and tools"]] as const) {
    expect(nodes.find(node => node.id === `${id}.title`)?.text).toBe(label);
    expect(nodes.find(node => node.id === id)?.a11y).toMatchObject({ role: "group", label });
    expect(nodes.some(node => node.id === `${id}.toggle`)).toBe(false);
   }
   expect(nodes.some(node => node.id === "n7")).toBe(true);
   expect(nodes.some(node => node.id === "n22")).toBe(true);
  }
 });
 it("should separate controller link from machine mode across connection layouts and states", async () => {
  const common = new URL("../../../../examples/shared-screens/machine-v1/common/", import.meta.url);
  const viewports = [
   { width: 500, height: 300, shape: "rect", density: 1, orientation: "landscape" },
   { width: 800, height: 480, shape: "rect", density: 1, orientation: "landscape" },
   { width: 256, height: 144, shape: "rect", density: 1, orientation: "landscape" },
   { width: 320, height: 120, shape: "rect", density: 1, orientation: "landscape" },
   { width: 640, height: 200, shape: "rect", density: 1, orientation: "landscape" },
   { width: 360, height: 360, shape: "round", density: 1, orientation: "portrait" },
   { width: 280, height: 280, shape: "round", density: 1, orientation: "portrait" },
   { width: 200, height: 200, shape: "round", density: 1, orientation: "portrait" },
   { width: 600, height: 600, shape: "round", density: 1, orientation: "portrait" },
   { width: 640, height: 172, shape: "rect", density: 1, orientation: "landscape" },
  ];
  for (const viewport of viewports) {
   const { driver, snapshot } = await open("connection", [], {}, {}, common, "idle", {}, viewport);
   const connected = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, connection_state: "connected", machine_state: "Idle", timestamp: 2 } as never }));
   expect(connected.nodes.find(node => node.id === "n6.status")?.text).toBe("Connected");
   expect(connected.nodes.find(node => node.id === "machine-mode-status")?.text).toBe("Machine · Idle");
  }
  const states = [
   ["connecting", "Connecting"], ["closing", "Closing"], ["disconnected", "Disconnected"], ["error", "Error"],
  ] as const;
  const wide = await open("connection", [], {}, {}, common);
  for (const [connection_state, label] of states) {
   const effects = wide.driver.send({ kind: "machine_snapshot", snapshot: { ...wide.snapshot, connection_state, timestamp: wide.driver.now + 1 } as never });
   const current = frame(effects);
   expect(current.nodes.find(node => node.id === "n6.status")?.text).toBe(label);
   expect(current.nodes.some(node => node.id === "machine-mode-status")).toBe(false);
   expect(effects.filter(effect => effect.kind === "machine_request")).toEqual([]);
  }
  const wide_review = await open("connection-review", [], {}, {}, set);
  const wide_status = frame(wide_review.driver.send({ kind: "machine_snapshot", snapshot: { ...wide_review.snapshot, connection_state: "connected", machine_state: "Idle", timestamp: 2 } as never }));
  expect(wide_status.nodes.find(node => node.id === "n22.status")?.text).toBe("Connected");
  expect(wide_status.nodes.find(node => node.id === "machine-mode-status")?.text).toBe("Machine · Idle");
  expect(wide_status.nodes.some(node => node.id === "n30")).toBe(false);
  const small_review = await open("connection-review", [], {}, {}, set, "idle", {}, { width: 480, height: 320, shape: "rect", density: 1, orientation: "landscape" });
  const reviewed = frame(small_review.driver.send({ kind: "machine_snapshot", snapshot: { ...small_review.snapshot, connection_state: "connected", machine_state: "Idle", timestamp: 2 } as never }));
  expect(reviewed.nodes.find(node => node.id === "n6.status")?.text).toBe("Connected");
  expect(reviewed.nodes.find(node => node.id === "machine-mode-status")?.text).toBe("Machine · Idle");
  expect(reviewed.nodes.some(node => node.id === "n14")).toBe(false);
 });
 it("should report every supported controller link state across large and small connection roots", async () => {
  const large = new URL("../universal-large/", set);
  const small = new URL("../universal-small/", set);
  const cases = [
   ...[
    { width: 256, height: 144, shape: "rect", density: 1, orientation: "landscape" },
    { width: 480, height: 320, shape: "rect", density: 1, orientation: "landscape" },
    { width: 800, height: 480, shape: "rect", density: 1, orientation: "landscape" },
   ].map(viewport => ({ root: large, screen: "connection", viewport })),
   ...[
    { width: 480, height: 320, shape: "rect", density: 1, orientation: "landscape" },
    { width: 240, height: 320, shape: "rect", density: 1, orientation: "landscape" },
    { width: 320, height: 120, shape: "rect", density: 1, orientation: "landscape" },
    { width: 400, height: 200, shape: "rect", density: 1, orientation: "landscape" },
    { width: 360, height: 360, shape: "round", density: 1, orientation: "portrait" },
    { width: 280, height: 280, shape: "round", density: 1, orientation: "portrait" },
    { width: 200, height: 200, shape: "round", density: 1, orientation: "portrait" },
    { width: 600, height: 600, shape: "round", density: 1, orientation: "portrait" },
    { width: 640, height: 172, shape: "rect", density: 1, orientation: "landscape" },
   ].flatMap(viewport => [
    { root: small, screen: "connection", viewport },
    { root: small, screen: "connection-review", viewport },
   ]),
  ];
  const states = [
   ["connected", "Connected"], ["connecting", "Connecting"], ["closing", "Closing"],
   ["disconnected", "Disconnected"], ["error", "Error"],
  ] as const;
  for (const screen_case of cases) {
   let opened: Awaited<ReturnType<typeof open>>;
   try {
    opened = await open(screen_case.screen, [], {}, {}, screen_case.root, "idle", {}, screen_case.viewport);
   } catch (error) {
    throw new Error(`Could not decode ${screen_case.screen} for ${screen_case.root.pathname} at ${screen_case.viewport.width}x${screen_case.viewport.height} ${screen_case.viewport.shape}: ${String(error)}`);
   }
   const { driver, snapshot } = opened;
   for (const [connection_state, expected] of states) {
    const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, connection_state, timestamp: driver.now + 1 } as never });
    const current = frame(effects);
    expect(current.nodes.find(node => node.id.endsWith(".status"))?.text).toBe(expected);
    expect(current.nodes.find(node => node.id === "machine-mode-status")?.text).toBe(connection_state === "connected" ? "Machine · Idle" : undefined);
    expect(effects.filter(effect => effect.kind === "machine_request")).toEqual([]);
   }
  }
 });
 it("should show the current PWM value separately from the next fan action", async () => {
  const { nodes } = await open("fans", [fan(0), fan(1)], {}, { fan1: { value: 255, unit: "pwm", validity: "known", observed_at: 1 } });
  expect(nodes.find(node => node.id === "fan_reading_issue_0.label")?.text).toBe("No reading");
  expect(nodes.some(node => node.id === "fan_status_0.value")).toBe(false);
  expect(nodes.find(node => node.id === "fan_status_1.label")?.text).toBe("Reported PWM");
  expect(nodes.find(node => node.id === "fan_status_1.value")?.text).toBe("255");
  expect(nodes.some(node => node.id === "fan_reading_issue_1.label")).toBe(false);
  expect(nodes.find(node => node.id === "fan_control_0")?.text).toBe("Set off");
  expect(nodes.find(node => node.id === "fan_control_1")?.text).toBe("Turn off");
 });
 it("should show only a fresh, bounded mapped PWM reading in the fan meter", async () => {
  const shared = new URL("../../../../examples/shared-screens/machine-v1/outputs/", import.meta.url);
  const viewports = [
   { width: 256, height: 144, shape: "rect", density: 1, orientation: "landscape" },
   { width: 360, height: 360, shape: "round", density: 1, orientation: "portrait" },
   { width: 480, height: 320, shape: "rect", density: 1, orientation: "landscape" },
   { width: 640, height: 172, shape: "rect", density: 1, orientation: "landscape" },
   { width: 800, height: 480, shape: "rect", density: 1, orientation: "landscape" },
   { width: 600, height: 600, shape: "round", density: 1, orientation: "portrait" },
  ];
  for (const viewport of viewports) {
   for (const [value, expected] of [[0, "0%"], [128, "50%"], [255, "100%"]] as const) {
    const { nodes } = await open("fan", [fan(0)], { fan_output: "fan0", fan_unit: "pwm" },
     { fan0: { value, unit: "pwm", validity: "known", observed_at: 1 } }, shared, "idle", {}, viewport);
    const readout = nodes.find(node => node.id.endsWith(".readout"));
    expect(readout?.text).toBe(expected);
    expect(nodes.some(node => node.id === "n11.bar" || node.id === "n10.bar")).toBe(true);
   }
   for (const [value, unit, validity, reason] of [
    [128, "pwm", "stale", "Stale"],
    [256, "pwm", "known", "Invalid reading"],
    [128, "celsius", "known", "Unit mismatch"],
    [null, "pwm", "unknown", "No reading"],
    [1, "pwm", "known", "<1%"],
    [2, "pwm", "known", "<1%"],
   ] as const) {
    const { nodes } = await open("fan", [fan(0)], { fan_output: "fan0", fan_unit: "pwm" },
     { fan0: { value, unit, validity, observed_at: 1 } }, shared, "idle", {}, viewport);
    expect(nodes.find(node => node.id === "fan_readback_status.value")?.text).toBe(reason);
    expect(nodes.some(node => node.id.endsWith(".readout") || node.id.endsWith(".readout_none") || node.id === "n11.bar" || node.id === "n10.bar")).toBe(false);
   }
  }
 });
 it("should decode the fan, switch and tool screens of every interface set with many devices", async () => {
  const many = (kind: string) => Array.from({ length: 40 }, (_, index) => ({ ...fan(index), kind, id: `${kind}${index}` }));
  for await (const path of new Bun.Glob("*/{fans,switches,tools,heaters,spindles}.yaml").scan(new URL("../", set).pathname)) {
   const [family, file] = path.split("/") as [string, string];
   await open(file.slice(0, -5), [...many("fan"), ...many("switch"), ...many("hotend"), ...many("heater"), ...many("spindle")], { tool_count: 16 }, {}, new URL(`../${family}/`, set));
  }
 }, 30000);
 it("should never interpret a zero in a different unit as permission for full fan power", async () => {
  const { driver, nodes } = await open("fans", [fan(0)], {}, { fan0: { value: 0, unit: "switch", validity: "known", observed_at: 1 } });
  expect(nodes.find(node => node.id === "fan_reading_issue_0.label")?.text).toBe("Unit mismatch");
  expect(nodes.find(node => node.id === "fan_control_0")?.text).toBe("Set off");
  expect(tapFan(driver, nodes, 0)).toEqual([{ kind: "set_output", output_id: "fan0", unit: "pwm", value: 0 }]);
 });
 it("should offer only Off without a fan reading and full power at a reported zero", async () => {
  const { driver, nodes } = await open("fans", [fan(0), fan(1)], {}, { fan1: { value: 0, unit: "pwm", validity: "known", observed_at: 1 } });
  expect(nodes.find(node => node.id === "fan_control_0")?.text).toBe("Set off");
  expect(nodes.find(node => node.id === "fan_control_1")?.text).toBe("Set full");
  expect(tapFan(driver, nodes, 0)).toEqual([{ kind: "set_output", output_id: "fan0", unit: "pwm", value: 0 }]);
  expect(tapFan(driver, nodes, 1)).toEqual([{ kind: "set_output", output_id: "fan1", unit: "pwm", value: 255 }]);
 });
 it("should send the tapped row's own device, and nothing when the output cannot be operated", async () => {
  const known = Object.fromEntries([0, 1, 2].map(index => [`fan${index}`, { value: 0, unit: "pwm", validity: "known", observed_at: 1 }]));
  const { driver, nodes } = await open("fans", [fan(0), fan(1), { ...fan(2), controllable: false }], {}, known);
  expect(tapFan(driver, nodes, 1)).toEqual([{ kind: "set_output", output_id: "fan1", unit: "pwm", value: 255 }]);
  expect(tapFan(driver, nodes, 2)).toEqual([]);
 });
 it("should offer one tool button per extruder", async () => {
  for (const count of [1, 3]) expect(ids((await open("tools", [], { tool_count: count })).nodes, "select_tool").length).toBe(count);
 });
 it("should not offer a tool change during a job", async () => {
  for (const [job, enabled] of [["idle", true], ["running", false]] as const) {
   const { nodes } = await open("tools", [], { tool_count: 3 }, {}, set, job);
   expect(ids(nodes, "select_tool").slice(1).some(node => (node as unknown as { interaction: { enabled: boolean } }).interaction.enabled)).toBe(enabled);
  }
 });
 it("should show no rows, and still decode, for a report without the device fields", async () => {
  const { nodes } = await open("fans", [], { devices: undefined, unmapped_count: undefined });
  expect(ids(nodes, "fan_control")).toEqual([]);
 });
 it.each(["rpm", "normalized"])("should fit all %s presets on short spindle panels", async unit => {
  const shared = new URL("../../shared-screens/machine-v1/common/", set);
  for (const [screen, root] of [["spindle", shared], ["spindle-alt", shared], ["spindle", new URL("../universal-small/", set)]] as const) {
   const { driver } = await open(screen, [], { spindle: true, spindle_output: "s0", spindle_unit: unit }, {}, root);
   try {
    for (const [width, height] of [[640, 172], [256, 144]] as const) {
     const effects = driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width, height } });
     expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
     const labels = unit === "rpm" ? ["Off", "500 rpm", "1000 rpm", "3000 rpm", "6000 rpm"] : ["Off · 0%", "10%", "25%", "50%", "75%", "100%"];
     const presets = frame(effects).nodes.filter(node => labels.includes(node.text ?? ""));
     expect(presets.map(node => node.text)).toEqual(labels);
     expect(new Set(presets.map(node => node.bounds.y)).size).toBe(2);
     for (const preset of presets) expect(preset.clip).toEqual(preset.bounds);
    }
   } finally { driver.runtime.dispose(); }
  }
 });
 it.each(["rpm", "normalized"])("should show only matching %s spindle presets and preserve the zero request", async unit => {
  const { driver, nodes } = await open("spindle", [], { spindle: true, spindle_output: "s0", spindle_unit: unit });
  try {
   const captions = nodes.map(node => node.text);
   expect(captions.includes("6000 rpm")).toBe(unit === "rpm");
   expect(captions.includes("100%")).toBe(unit === "normalized");
   const off = nodes.find(node => node.text === (unit === "rpm" ? "Off" : "Off · 0%"));
   if (!off) throw Error("No matching spindle off action");
   const x = off.bounds.x + off.bounds.width / 2;
   const y = off.bounds.y + off.bounds.height / 2;
   const effects = (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
    kind: "input", event: { kind, id: 1, source: "touch", x, y, timestamp: driver.now + 1, repeat: false },
   }));
   const requests = effects.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []);
   expect(requests).toHaveLength(1);
   expect(requests[0]).toMatchObject({ kind: "set_output", output_id: "s0", unit, value: 0 });
  } finally {
   driver.runtime.dispose();
  }
 });
 it("should explain a missing spindle mapping without presenting presets", async () => {
  const { driver, nodes } = await open("spindle", [], { spindle: true });
  try {
   const captions = nodes.map(node => node.text);
   expect(captions).toContain("Spindle not configured");
   expect(captions).not.toContain("6000 rpm");
   expect(captions).not.toContain("100%");
  } finally {
   driver.runtime.dispose();
  }
 });
 it("should drive the spindle chosen in the list, not the first one", async () => {
  const spindle = (index: number) => ({ ...fan(index), kind: "spindle", id: `s${index}`, unit: "normalized" });
  const { driver, nodes } = await open("spindles", [spindle(0), spindle(1)], { spindle: true, spindle_output: "s0", spindle_unit: "normalized" });
  expect(ids(nodes, "spindle_open").length).toBe(2);
  const click = (list: typeof nodes, find: (node: (typeof nodes)[number]) => boolean) => {
   const { bounds } = list.find(find) as unknown as { bounds: { x: number; y: number; width: number; height: number } };
   const at = { x: bounds.x + bounds.width / 2, y: bounds.y + bounds.height / 2 };
   return (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({ kind: "input", event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, ...at } } as never));
  };
  const read = click(nodes, node => node.id === "spindle_open_1").find(effect => effect.kind === "read_content");
  if (read?.kind !== "read_content") throw new Error("spindle screen not requested");
  const loaded = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: await Bun.file(new URL(read.path.split("/").at(-1)!, set)).bytes() });
  const opened = frame(loaded).nodes;
  expect(opened.some(node => node.text === "s1")).toBe(true);
  const half = opened.find(node => node.text === "50%")!;
  const input = (event: Record<string, unknown>) => driver.send({ kind: "input", event: { timestamp: driver.now + 1, repeat: false, ...event } } as never);
  input({ kind: "focus", node_id: half.id, source: "platform" });
  const sent = input({ kind: "activate", source: "button" }).flatMap(effect => effect.kind === "machine_request" ? [JSON.stringify(effect.intent)] : []);
  expect(sent.length).toBe(1);
  expect(sent[0]).toContain('"s1"');
 });
 it("should fall back to the first spindle when the chosen one vanishes after a reconnect", async () => {
  const spindle = (index: number) => ({ ...fan(index), kind: "spindle", id: `s${index}`, unit: "normalized" });
  const extra = { spindle: true, spindle_output: "s0", spindle_unit: "normalized" };
  const { driver, nodes, snapshot } = await open("spindles", [spindle(0), spindle(1)], extra);
  const { bounds } = nodes.find(node => node.id === "spindle_open_1") as unknown as { bounds: { x: number; y: number; width: number; height: number } };
  const at = { x: bounds.x + bounds.width / 2, y: bounds.y + bounds.height / 2 };
  const send = (event: Record<string, unknown>) => driver.send({ kind: "input", event: { timestamp: driver.now + 1, repeat: false, ...event } } as never);
  const read = (["pointer_down", "pointer_up"] as const).flatMap(kind => send({ kind, source: "pointer", id: 1, ...at })).find(effect => effect.kind === "read_content");
  if (read?.kind !== "read_content") throw new Error("spindle screen not requested");
  driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: await Bun.file(new URL(read.path.split("/").at(-1)!, set)).bytes() });
  const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, session_id: 2, timestamp: 2, interface_profile: { ...snapshot.interface_profile, devices: [spindle(0)] } } as never });
  const half = frame(effects).nodes.find(node => node.text === "50%")!;
  send({ kind: "focus", node_id: half.id, source: "platform" });
  const sent = send({ kind: "activate", source: "button" }).flatMap(effect => effect.kind === "machine_request" ? [JSON.stringify(effect.intent)] : []);
  expect(sent.length).toBe(1);
  expect(sent[0]).toContain('"s0"');
 });
 it("should keep encoder order and focus as fans come and go, never commanding a vanished one", async () => {
  const known = Object.fromEntries([0, 1, 2].map(index => [`fan${index}`, { value: 0, unit: "pwm", validity: "known", observed_at: 1 }]));
  const { driver, snapshot } = await open("fans", [fan(0), fan(1), fan(2)], {}, known);
  const send = (event: Record<string, unknown>) => driver.send({ kind: "input", event: { timestamp: driver.now + 1, repeat: false, source: "button", ...event } } as never);
  const focused = () => driver.runtime.get_snapshot().focus_id;
  const order: (string | undefined)[] = [];
  for (let step = 0; step < 12; step++) { send({ kind: "focus_next" }); order.push(focused()); }
  const rows = order.filter(id => id?.startsWith("fan_")).map(id => id!.replace(".hit", ""));
  expect(rows.slice(rows.indexOf("fan_name_0"), rows.indexOf("fan_name_0") + 4)).toEqual(["fan_name_0", "fan_control_0", "fan_name_1", "fan_control_1"]);
  const report = (list: unknown[]) => driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 2, interface_profile: { ...snapshot.interface_profile, devices: list } } as never });
  for (let step = 0; step < order.length && focused() !== "fan_control_1"; step++) send({ kind: "focus_next" });
  expect(focused()).toBe("fan_control_1");
  report([fan(0), fan(1), fan(2), fan(3)]);
  expect(focused()).toStartWith("fan_control_1");
  report([fan(0)]);
  expect(focused() ?? "").not.toStartWith("fan_control_1");
  const sent = send({ kind: "activate" }).flatMap(effect => effect.kind === "machine_request" ? [JSON.stringify(effect.intent)] : []);
  expect(sent.join()).not.toContain("fan1");
 });
 it("should offer homing for each configured axis, two to six", async () => {
  for (const count of [2, 3, 4, 5, 6]) {
   const names = ["x", "y", "z", "a", "b", "c"].slice(0, count);
   const axes = Object.fromEntries(names.map(name => [name, { value: 0, unit: "mm", validity: "known", observed_at: 1 }]));
   const { nodes } = await open("homing", [], { cnc: true }, {}, set, "idle", axes);
   const labels = nodes.map(node => (node as unknown as { text?: string }).text ?? "");
   expect(labels.filter(label => /^Reference [XYZABC]$/.test(label))).toEqual(names.map(name => `Reference ${name.toUpperCase()}`));
  }
 });
});
