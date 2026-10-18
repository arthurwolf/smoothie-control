import type { JsonValue } from "../../../packages/contracts/src/index.ts";

/** Synthetic connected Smoothieware machine (never product data) that exercises every `machine.*` path the machine components bind. */
export const meas = (value: number, unit: string, validity = "known"): JsonValue => ({ value, unit, observed_at: 1000, validity });
export const SNAPSHOT: Record<string, JsonValue> = {
 session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000, capabilities: { jog: true, home: true, probe: true },
 axes: { x: meas(120.5, "mm"), y: meas(80.25, "mm"), z: meas(12.4, "mm"), a: meas(30, "deg") },
 work_axes: { x: meas(20.5, "mm"), y: meas(10.25, "mm"), z: meas(2.4, "mm") }, machine_axes: { x: meas(120.5, "mm"), y: meas(80.25, "mm"), z: meas(12.4, "mm") },
 homed: { x: "known_homed", y: "known_homed", z: "known_unhomed", a: "unknown" }, endstops: { x_min: "open", y_min: "triggered", z_min: "open" },
 outputs: { spindle: meas(8000, "rpm"), fan: meas(40, "percent"), laser: meas(25, "percent") },
 temperatures: { T: meas(205.3, "celsius"), B: meas(59.8, "celsius"), C: meas(31, "celsius") }, targets: { T: meas(210, "celsius"), B: meas(60, "celsius") },
 job: { state: "running", path: "/sd/gcode/benchy.gcode", percent: meas(42, "percent"), elapsed_s: meas(1260, "s"), remaining_s: meas(1740, "s"), layer: meas(42, "count"), layer_count: meas(100, "count") },
 alarms: [{ code: "ALARM:1", message: "Hard limit" }],
 interface_profile: { status: "known", source: "fixture", printer: true, cnc: true, laser: true, plotter: false, lathe: false, extruder: true, heated_bed: true, spindle: true, probe: true, fan: true, hotend_output: "T", bed_output: "B", fan_output: "fan", spindle_output: "spindle", hotend_unit: "celsius", bed_unit: "celsius", fan_unit: "percent", spindle_unit: "rpm" },
 overrides: { feed: meas(100, "percent"), speed: meas(100, "percent"), flow: meas(95, "percent") }, spindle: { speed: meas(8000, "rpm") }, laser: { power: meas(25, "percent") },
 tool: meas(1, "count"), work_offset: meas(1, "count"), probe: "open", door: "closed", coolant: "off", light: "on", sd_present: true,
 power: { state: "on", voltage: meas(24.1, "volt"), current: meas(3.2, "amp") }, network: { connected: true, ssid: "workshop", ip: "10.0.0.7", rssi: meas(-61, "dbm") },
 fans: [{ id: "fan", percent: meas(40, "percent"), rpm: meas(3200, "rpm") }],
};
