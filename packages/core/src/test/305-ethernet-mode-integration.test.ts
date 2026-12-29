// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type JsonValue } from "@smoothie-control/contracts";
import { authored_screen_bytes, config, Driver, frame } from "./runtime_helpers";

for (const [width, height, shape] of [
 [256, 144, "rect"], [360, 360, "round"], [640, 172, "rect"], [1024, 600, "rect"],
] as const) {
 it(`writes only a reviewed Ethernet mode at ${width} × ${height}`, async () => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
   controls: "two_button", viewport: {...config().viewport, width, height, shape}});
  /** Inject a wired observation without touching the host network. */
  function report(ethernet: JsonValue, simulated = false) {
   const effects = driver.send({kind: "host_root_changed", root: "network", value: {ethernet, simulated}});
   expect(effects.filter(effect => ["diagnostic", "setting_write", "machine_request"].includes(effect.kind))).toEqual([]);
   return frame(effects).nodes;
  }
  /** Focus and activate a stable node through the public input boundary. */
  function activate(node_id: string) {
   const focused = driver.send({kind: "input", event: {kind: "focus", source: "button", repeat: false, node_id, timestamp: driver.now + 1}});
   expect(focused.filter(effect => ["diagnostic", "setting_write", "machine_request"].includes(effect.kind))).toEqual([]);
   expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
   return driver.send({kind: "input", event: {kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}});
  }
  try {
   const path = "shared/device-v1/responsive/ethernet.yaml";
   const read = driver.send({kind: "start", interface_id: "printer", entry_screen: path}).find(effect => effect.kind === "read_content");
   if (!read) throw new Error("Missing Ethernet screen");
   const loaded = driver.send({kind: "content_loaded", key: read.key, path, bytes: await authored_screen_bytes(read)});
   expect(loaded.filter(effect => ["diagnostic", "setting_write", "machine_request"].includes(effect.kind))).toEqual([]);
   const base = {state: "disconnected", mode: "unknown", observation_stale: false};
   for (const [carrier, expected] of [[true, "Waiting for network"], [false, "Cable disconnected"], [null, "Carrier unknown"]] as const) {
    const nodes = report({...base, carrier});
    expect(nodes.find(node => node.id === "ethernet_status.text")?.text).toBe(expected);
    expect(nodes.find(node => node.id === "ethernet_address.value")?.text).toBe("No reading");
   }
   for (const [configured, desired, option] of [["unknown", "client", 0], ["client", "router", 1], ["router", "client", 0]] as const) {
    const current = report({...base, mode: configured});
    expect(current.find(node => node.id === "ethernet_mode")?.interaction.enabled).toBe(false);
    const selection = activate(`ethernet_choice.hit.${option}`);
    expect(selection.filter(effect => ["diagnostic", "setting_write", "machine_request"].includes(effect.kind))).toEqual([]);
    const button = frame(selection).nodes.find(node => node.id === "ethernet_mode");
    expect(button?.text).toBe("Apply " + desired);
    expect(button?.interaction.enabled).toBe(true);
    const applied = activate("ethernet_mode");
    expect(applied.flatMap(effect => effect.kind === "setting_write" ? [[effect.key, effect.value]] : []))
     .toEqual([["ethernet.mode", desired]]);
    expect(applied.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
    expect(frame(applied).nodes.find(node => node.id === "ethernet_mode")?.interaction.enabled).toBe(false);
   }
   const client = {...base, mode: "client", applied_mode: "client", ip: "192.0.2.1"};
   report(client);
   activate("ethernet_choice.hit.1");
   const changed = report({...client, mode: "unknown"});
   expect(changed.some(node => node.id.startsWith("ethernet_choice.dot."))).toBe(false);
   expect(changed.find(node => node.id === "ethernet_mode")?.interaction.enabled).toBe(false);
   for (const [patch, simulated] of [
    [{applying: true}, false], [{observation_stale: true}, false], [{state: "unavailable"}, false], [{}, true],
   ] as const) {
    report(client);
    activate("ethernet_choice.hit.1");
    const blocked = report({...client, ...patch}, simulated);
    for (const id of ["ethernet_choice.hit.0", "ethernet_choice.hit.1", "ethernet_mode"])
     expect(blocked.find(node => node.id === id)?.interaction.enabled).toBe(false);
    expect(report(client).find(node => node.id === "ethernet_mode")?.interaction.enabled).toBe(false);
   }
   const error = "Wired configuration refused. ".repeat(9) + "Check the interface.";
   const failed = report({...client, observation_stale: true, error});
   expect(failed.find(node => node.id === "ethernet_error_detail")?.text).toBe(error);
   expect(failed.find(node => node.id === "ethernet_address.value")?.text).toBe("No reading");
   expect(failed.find(node => node.id === "ethernet_applied.value")?.text).toBe("Not verified");
   const recovered = report(client);
   expect(recovered.some(node => node.id.startsWith("ethernet_error"))).toBe(false);
   expect(recovered.find(node => node.id === "ethernet_address.value")?.text).toBe(client.ip);
  } finally { driver.runtime.dispose(); }
 });
}
