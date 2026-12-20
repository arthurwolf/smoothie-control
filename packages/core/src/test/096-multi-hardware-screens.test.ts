import { describe, expect, it } from "bun:test";
import { registry } from "./components_helpers.ts";
import { Driver, frame } from "./runtime_helpers.ts";

const set = new URL("../../../../examples/interface-sets/universal-large/", import.meta.url);

/** Open one shipped screen and feed it a machine with the given host-mapped devices. */
async function open(screen: string, devices: Record<string, unknown>[], extra: Record<string, unknown> = {}, outputs: Record<string, unknown> = {}, root: URL = set, job = "idle", axes: Record<string, unknown> = {}) {
 const driver = new Driver({ registry, viewport: { width: 800, height: 480, shape: "rect", density: 1, orientation: "landscape" } as never });
 const started = driver.send({ kind: "start", interface_id: "test", entry_screen: `${screen}.yaml` });
 const read = started.find(effect => effect.kind === "read_content");
 if (read?.kind !== "read_content") throw new Error("no content read");
 const loaded = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: await Bun.file(new URL(`${screen}.yaml`, root)).bytes() });
 const snapshot = { session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1, capabilities: { set_output: true, tool: true }, axes, outputs, temperatures: {}, job: { state: job }, alarms: [], tool: { value: 0, validity: "known", observed_at: 1 },
  interface_profile: { status: "ready", source: "/sd/config", printer: true, extruder: true, fan: true, tool_count: 1, unmapped_count: 0, devices, ...extra } };
 const effects = driver.send({ kind: "machine_snapshot", snapshot: snapshot as never });
 const problems = [...loaded, ...effects].flatMap(effect => effect.kind === "diagnostic" ? [effect.error.message] : []);
 expect(problems).toEqual([]);
 return { driver, nodes: frame(effects).nodes, snapshot };
}
const fan = (index: number) => ({ kind: "fan", id: `fan${index}`, label: `Fan ${index}`, unit: "pwm", role: "", controllable: true });
const ids = (nodes: readonly { id: string }[], prefix: string) => nodes.filter(node => new RegExp(`^${prefix}_\\d+$`).test(node.id));

describe("screens adapt to the number of devices", () => {
 it("should show one fan row per mapped fan, none for none, and at most 16", async () => {
  for (const count of [0, 1, 3, 40]) {
   const { nodes } = await open("fans", Array.from({ length: count }, (_, index) => fan(index)));
   expect(ids(nodes, "fan_switch").length).toBeLessThanOrEqual(16);
   expect(ids(nodes, "fan_switch").length > 0).toBe(count > 0);
   if (count === 1 || count === 3) expect(ids(nodes, "fan_switch").length).toBe(count);
  }
 });
 it("should show each switch position from the last commanded value", async () => {
  const { nodes } = await open("fans", [fan(0), fan(1)], {}, { fan1: { value: 255, unit: "pwm", validity: "known", observed_at: 1 } });
  expect(ids(nodes, "fan_switch").map(node => nodes.some(part => part.id === `${node.id}.thumb_on`))).toEqual([false, true]);
 });
 it("should decode the fan, switch and tool screens of every interface set with many devices", async () => {
  const many = (kind: string) => Array.from({ length: 40 }, (_, index) => ({ ...fan(index), kind, id: `${kind}${index}` }));
  for await (const path of new Bun.Glob("*/{fans,switches,tools,heaters,spindles}.yaml").scan(new URL("../", set).pathname)) {
   const [family, file] = path.split("/") as [string, string];
   await open(file.slice(0, -5), [...many("fan"), ...many("switch"), ...many("hotend"), ...many("heater"), ...many("spindle")], { tool_count: 16 }, {}, new URL(`../${family}/`, set));
  }
 }, 30000);
 it("should disable a switch whose state is unknown and let Off establish it", async () => {
  const { driver, nodes } = await open("fans", [fan(0), fan(1)], {}, { fan1: { value: 0, unit: "pwm", validity: "known", observed_at: 1 } });
  expect(nodes.some(node => node.id === "fan_off_0")).toBe(true);
  expect(nodes.some(node => node.id === "fan_off_1")).toBe(false);
  const tap = (id: string) => {
   const { bounds } = nodes.find(node => node.id === id || node.id === `${id}.hit`) as unknown as { bounds: { x: number; y: number; width: number; height: number } };
   const at = { x: bounds.x + bounds.width / 2, y: bounds.y + bounds.height / 2 };
   return (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({ kind: "input", event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, ...at } } as never))
    .flatMap(effect => effect.kind === "machine_request" ? [JSON.stringify(effect.intent)] : []);
  };
  expect(tap("fan_switch_0")).toEqual([]);
  const sent = tap("fan_off_0");
  expect(sent.length).toBe(1);
  expect(sent[0]).toContain('"fan0"');
  expect(sent[0]).toContain('"value":0');
 });
 it("should send the tapped row's own device, and nothing when the output cannot be operated", async () => {
  const known = Object.fromEntries([0, 1, 2].map(index => [`fan${index}`, { value: 0, unit: "pwm", validity: "known", observed_at: 1 }]));
  const { driver, nodes } = await open("fans", [fan(0), fan(1), { ...fan(2), controllable: false }], {}, known);
  const tap = (id: string) => {
   const { bounds } = nodes.find(node => node.id === `${id}.hit`) as unknown as { bounds: { x: number; y: number; width: number; height: number } };
   const at = { x: bounds.x + bounds.width / 2, y: bounds.y + bounds.height / 2 };
   const send = (kind: "pointer_down" | "pointer_up") => driver.send({ kind: "input", event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, ...at } } as never);
   return [...send("pointer_down"), ...send("pointer_up")]
    .flatMap(effect => effect.kind === "machine_request" ? [JSON.stringify(effect)] : []);
  };
  const sent = tap("fan_switch_1");
  expect(sent.length).toBe(1);
  expect(sent[0]).toContain('"fan1"');
  expect(tap("fan_switch_2")).toEqual([]);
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
  expect(ids(nodes, "fan_switch")).toEqual([]);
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
  const half = opened.find(node => (node as { text?: string }).text === "50 % spindle output")!;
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
  const half = frame(effects).nodes.find(node => (node as { text?: string }).text === "50 % spindle output")!;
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
  expect(rows.slice(rows.indexOf("fan_name_0"), rows.indexOf("fan_name_0") + 4)).toEqual(["fan_name_0", "fan_switch_0", "fan_name_1", "fan_switch_1"]);
  const report = (list: unknown[]) => driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 2, interface_profile: { ...snapshot.interface_profile, devices: list } } as never });
  while (!focused()?.startsWith("fan_switch_1")) send({ kind: "focus_next" });
  report([fan(0), fan(1), fan(2), fan(3)]);
  expect(focused()).toStartWith("fan_switch_1");
  report([fan(0)]);
  expect(focused() ?? "").not.toStartWith("fan_switch_1");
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
