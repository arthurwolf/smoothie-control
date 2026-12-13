import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type CoreEffect, type InputEvent, type MachineSnapshot } from "@smoothie-control/contracts";
import { authored_screen_bytes, deliver_authored, Driver, frame } from "./runtime_helpers";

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
