// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1,
 capabilities: { "query.machine_config": true }, axes: {}, outputs: {}, temperatures: {}, alarms: [],
 job: { state: "running" }, work_offset: { value: 9, unit: "", validity: "known", observed_at: 1 },
 interface_profile: {
  status: "ready", source: "/sd/config", printer: false, cnc: true, laser: false, plotter: false,
  lathe: false, extruder: false, heated_bed: false, spindle: true, probe: true, fan: false,
  hotend_output: "", bed_output: "", fan_output: "", spindle_output: "", hotend_unit: "",
  bed_unit: "", fan_unit: "", spindle_unit: "", tool_count: 1, unmapped_count: 0,
 },
};

for (const [width, height, shape] of [
 [800, 480, "rect"], [320, 240, "rect"], [256, 144, "rect"], [640, 172, "rect"],
 [240, 240, "round"], [360, 360, "round"], [600, 600, "round"],
] as const) {
 const viewport = { ...config().viewport, width, height, shape };
 it(`separates link, mode and work system at ${width} × ${height}`, async () => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport });
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const loaded = await deliver_authored(driver, request_controller_screen(driver, "cnc", "connection-review.yaml"));
   expect(loaded.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
   const nodes = frame(loaded).nodes;
   const shift = height < 160 ? 1 : 0;
   expect(nodes.find(node => node.id === `n${6 - shift}.status`)?.text).toBe("Connected");
   expect(nodes.find(node => node.id === "machine-mode-status")?.text).toBe("Machine · Idle");
   expect(nodes.find(node => node.id === `n${12 - shift}.value`)?.text).toBe("Running");
   expect(nodes.find(node => node.id === `n${13 - shift}.value`)?.text).toBe("G59.3");
   const changed = driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, timestamp: driver.now + 1, machine_state: "Unknown",
    work_offset: { value: 2.5, unit: "", validity: "known", observed_at: 2 },
   } });
   expect(changed.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
   expect(frame(changed).nodes.find(node => node.id === "machine-mode-status")?.text).toBe("Waiting for status");
   expect(frame(changed).nodes.find(node => node.id === `n${13 - shift}.value`)?.text).toBe("Unavailable");
  } finally { driver.runtime.dispose(); }
 });
 it(`retains detected results independently of read delivery at ${width} × ${height}`, async () => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport });
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const loaded = await deliver_authored(driver, request_controller_screen(driver, "cnc", "discovery.yaml"));
   expect(loaded.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
   const shift = height < 160 ? 1 : 0;
   for (const [delivery, message] of [
    ["not_sent", "Read request not sent"], ["outcome_unknown", "No confirmed reply"],
    ["acknowledged", "Configuration read failed"], ["pending", undefined],
   ] as const) {
    const effects = driver.send({ kind: "host_root_changed", root: "live", value: {
     configuration_request_result: { delivery, ok: false },
    } });
    expect(effects.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
    const nodes = frame(effects).nodes;
    expect(nodes.find(node => node.id === "configuration_read_issue.message")?.text).toBe(message);
    expect(nodes.find(node => node.id === `n${7 - shift}`)?.interaction.enabled).toBe(delivery !== "pending");
    expect(nodes.find(node => node.id === `n${19 - shift}.value`)?.text).toBe("/sd/config");
    expect(nodes.find(node => node.id === `n${18 - shift}`)?.text)
     .toBe("Not detected · Printer · Laser · Plotter · Lathe · Extruder · Heated bed · Fan");
    expect(nodes.some(node => node.id === "profile_unreported")).toBe(false);
   }
  } finally { driver.runtime.dispose(); }
 });
}
