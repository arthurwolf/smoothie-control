// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, request_controller_screen } from "./runtime_helpers";

const fixture: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"},
};
const zero = {value: 0, unit: "volt", validity: "known", observed_at: 1000} as const;
const cases = [
 ["printer", 800, 480, "rect", "n10.value_mono", "n13.value", "n16.value_mono", "n10", "n6"],
 ["universal-large", 800, 480, "rect", "n26.value_mono", "n29.value", "n32.value_mono", "n26.value", "n22"],
 ["universal-small", 360, 360, "round", "n10", "n13", "n16.value", "n10.value", "n6"],
] as const;

for (const [family, width, height, shape, ip, ssid, signal, state, refresh] of cases) {
 const viewport = {...config().viewport, width, height, shape};
 it(`${family} preserves reported network identities and rejects invalid signal strength`, async () => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport});
  try {
   const network = {connected: true, ip: "", ssid: "", rssi: {...zero, unit: "dbm"}};
   driver.send({kind: "machine_snapshot", snapshot: {...fixture, network}});
   const view = frame(await deliver_authored(driver, request_controller_screen(driver, family, "live-network.yaml")));
   expect(view.nodes.find(n => n.id === ip)?.text).toBe("No reading");
   expect(view.nodes.find(n => n.id === ssid)?.text).toBe("No reading");
   expect(view.nodes.find(n => n.id === signal)?.text).toBe("0 dBm");
   for (const value of [-128, 1, -30.5]) {
    const changed = {...network, ip: "2001:db8::1", ssid: "Workshop " + value, rssi: {...network.rssi, value}};
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...fixture, network: changed}});
    expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
    const nodes = frame(effects).nodes;
    expect(nodes.find(n => n.id === ip)?.text).toBe(changed.ip);
    expect(nodes.find(n => n.id === ssid)?.text).toBe(changed.ssid);
    expect(nodes.find(n => n.id === signal)?.text).toBe("No reading");
    expect(nodes.some(n => n.id === "host_signal")).toBe(false);
   }
  } finally { driver.runtime.dispose(); }
 });

 it(`${family} keeps host power readings separate from status refresh delivery`, async () => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport});
  try {
   driver.send({kind: "machine_snapshot", snapshot: fixture});
   const view = frame(await deliver_authored(driver, request_controller_screen(driver, family, "live-power.yaml")));
   expect(view.nodes.find(n => n.id === state)?.text).toBe("No reading");
   const current = {...zero, unit: "ampere", value: 0.125};
   for (const [status, value] of [["unknown", -1], ["on", 1001], ["off", 0]] as const) {
    const power = {state: status, voltage: {...zero, value}, current};
    const effects = driver.send({kind: "machine_snapshot", snapshot: {...fixture, power}});
    expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
    const nodes = frame(effects).nodes;
    expect(nodes.find(n => n.id === state)?.text).toBe(status);
    expect(nodes.map(n => n.text)).toContain("0.125 A");
    expect(nodes.map(n => n.text)).toContain(value ? "No reading" : shape === "round" ? "0 V" : "0.00");
    expect(nodes.some(n => n.id === "supply_voltage")).toBe(value === 0 && shape === "rect");
   }
   const key = () => ({source: "button" as const, timestamp: driver.now + 1, repeat: false});
   driver.send({kind: "input", event: {kind: "focus", node_id: refresh, ...key()}});
   const sent = driver.send({kind: "input", event: {kind: "activate", ...key()}});
   const requests = sent.filter(e => e.kind === "machine_request");
   expect(requests.map(e => e.intent.kind)).toEqual(["refresh_status"]);
   expect(frame(sent).nodes.find(n => n.id === refresh)?.interaction.enabled).toBe(false);
   const denied = driver.send({kind: "machine_completed", key: requests[0]!.key, delivery_state: "not_sent",
    result: {ok: false, error: {code: "permission_denied", message: "Synthetic refusal", retryable: false}}});
   const after = frame(denied).nodes;
   expect(after.find(n => n.id === refresh)?.text).toBe("Not sent");
   expect(after.find(n => n.id === refresh)?.interaction.enabled).toBe(true);
   expect(after.find(n => n.id === state)?.text).toBe("off");
  } finally { driver.runtime.dispose(); }
 });
}
