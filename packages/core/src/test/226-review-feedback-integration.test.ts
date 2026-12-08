import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type CoreEffect, type InputEvent, type MachineSnapshot } from "@smoothie-control/contracts";
import { authored_screen_bytes, Driver, frame } from "./runtime_helpers";

const idle: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 0,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
};

async function load(driver: Driver, effects: readonly CoreEffect[]) {
 const request = effects.find(effect => effect.kind === "read_content");
 if (!request) throw new Error("Missing authored screen request");
 return driver.send({
  kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request),
 });
}

function input(driver: Driver, event: InputEvent) {
 return driver.send({ kind: "input", event: { ...event, timestamp: driver.now + 1 } });
}

it("sends a fan preset to the selected mapped output", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: {
   ...idle, capabilities: { set_output: true },
   interface_profile: {
    status: "ready", source: "fixture", printer: true, cnc: false, laser: false, plotter: false, lathe: false,
    extruder: true, heated_bed: false, spindle: false, probe: false, fan: true,
    hotend_output: "", bed_output: "", fan_output: "fan", spindle_output: "",
    hotend_unit: "", bed_unit: "", fan_unit: "pwm", spindle_unit: "",
    fan_outputs: ["fan", "fan2", "fan3"].map(id => ({ id, unit: "pwm" })),
   },
  } });
  const tune = frame(await load(driver, driver.send({ kind: "start", entry_screen: "tune.yaml", interface_id: "marlin" })));
  const list = tune.nodes.find(node => node.id === "tune_fans");
  if (!list) throw new Error("Missing cooling fan selection");
  expect(list.list_items?.map(item => item.text)).toEqual(["fan", "fan2", "fan3"]);
  const event = { timestamp: 0, repeat: false };
  input(driver, { ...event, kind: "focus", node_id: list.id, source: "platform" });
  input(driver, { ...event, kind: "select_item", node_id: list.id, item_key: "1", source: "keyboard" });
  const fan = frame(await load(driver, input(driver, { ...event, kind: "activate", source: "button" })));
  expect(fan.nodes.some(node => node.text === "Cooling fan · fan2")).toBe(true);
  const off = fan.nodes.find(node => node.text === "Off");
  if (!off) throw new Error("Missing fan Off control");
  expect(off.interaction.enabled).toBe(true);
  input(driver, { ...event, kind: "focus", node_id: off.id, source: "platform" });
  const requested = input(driver, { ...event, kind: "activate", source: "button" });
  expect(requested.filter(effect => effect.kind === "machine_request").map(effect => effect.intent)).toEqual([
   { kind: "set_output", output_id: "fan2", unit: "pwm", value: 0 },
  ]);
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
  await load(driver, driver.send({ kind: "start", entry_screen: "observe-axis.yaml", interface_id: "prusa" }));
  const queries = (elapsed: number) => driver.send({ kind: "tick" }, elapsed)
   .filter(effect => effect.kind === "machine_request" && effect.intent.kind === "query" && effect.intent.query_kind === "status");
  expect(queries(999)).toHaveLength(0);
  expect(queries(1)).toHaveLength(connection_state === "connected" ? 1 : 0);
  expect(queries(1000)).toHaveLength(connection_state === "connected" ? 1 : 0);
 } finally {
  driver.runtime.dispose();
 }
});
