// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, deliver_authored, frame, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-small"];
const fixture = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"},
 network: {connected: true, ip: "192.168.10.5"}, probe: "open",
 power: {state: "on", voltage: {value: 24.1, unit: "volt", validity: "known", observed_at: 1000}},
 interface_profile: {
  status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0,
  cnc: true, printer: false, laser: false, plotter: false, lathe: false,
  probe: true, extruder: false, heated_bed: false, spindle: false, fan: false,
  hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
  hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
 },
} satisfies MachineSnapshot;

/** Match authored IDs so translated labels and identical readings cannot select a different row. */
function node(view: RenderFrame, id: string): RenderFrame["nodes"][number] {
 const item = view.nodes.find(n => n.id === id);
 if (!item) throw Error("Missing diagnostics node " + id);
 return item;
}

/** The two cells share one row, separated by a visible gap. */
function expect_pair(view: RenderFrame, left_id: string, right_id: string): void {
 const left = node(view, left_id).bounds;
 const right = node(view, right_id).bounds;
 expect(left.width).toBeGreaterThan(0);
 expect(left.height).toBeGreaterThan(0);
 expect(right.y).toBe(left.y);
 expect(right.x).toBeGreaterThan(left.x + left.width);
 expect(right.width).toBeCloseTo(left.width, 1);
}

it.each(families)("%s shares the short diagnostics bar between readings and preserves focus on return", async family => {
 const viewport = {...config().viewport, width: 640, height: 172, shape: "rect" as const, orientation: "landscape" as const};
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport, controls: "two_button"});
 const key = () => ({source: "button" as const, repeat: false, timestamp: driver.now + 1});
 try {
  driver.send({kind: "machine_snapshot", snapshot: fixture});
  const initial = frame(await deliver_authored(driver, request_controller_screen(driver, family, "diagnostics.yaml")));
  expect_pair(initial, "n14", "n17");
  expect_pair(initial, "n20", "n23");
  expect_pair(initial, "n26", "n27");
  const shared = family !== "universal-small";
  const address = node(initial, shared ? "n19.value" : "n19");
  expect(address.text).toBe(fixture.network.ip);
  expect(address.clip).toEqual(address.bounds);
  expect(node(initial, shared ? "n22.value" : "n22").text).toBe("open");
  expect(node(initial, shared ? "n25.value" : "n25").text).toBe("24.1 V");
  const signals = node(initial, "diagnostic_signals").bounds;
  const host = node(initial, "diagnostic_host").bounds;
  expect(signals.y).toBeGreaterThan(host.y + host.height);
  expect(node(initial, "diagnostic_actions").bounds.y).toBeGreaterThan(signals.y + signals.height);

  const changes = driver.send({kind: "machine_snapshot", snapshot: {
   ...fixture, timestamp: 1001, sd_present: true,
   interface_profile: {...fixture.interface_profile, probe: false},
   network: {connected: true, ip: "2001:0db8:0000:0000:0000:0000:0000:0001"},
  }});
  expect(changes.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
  const changed = frame(changes);
  expect(changed.nodes.some(n => n.id === "n20" || n.id === "n22")).toBe(false);
  expect(node(changed, "n23").bounds.width).toBeCloseTo(node(changed, "diagnostic_signals").bounds.width, 1);
  expect(changed.nodes.some(n => n.id === "host_card_present")).toBe(true);
  expect(node(changed, shared ? "full_address" : "n19").text).toBe(
   (shared ? "Network address\n" : "") + "2001:0db8:0000:0000:0000:0000:0000:0001");

  const discovery = family === "universal-small" ? "discovery.yaml" : "shared/machine-v1/connection/discovery.yaml";
  for (const [id, path] of [["n26", "axis-info.yaml"], ["n27", discovery]] as const) {
   const focused = frame(driver.send({kind: "input", event: {kind: "focus", node_id: id, ...key()}}));
   expect(focused.focus_id).toBe(id);
   for (const peer of ["n26", "n27"]) {
    const action = node(focused, peer);
    expect(action.clip).toEqual(action.bounds);
    expect(action.bounds.height).toBeGreaterThanOrEqual(28);
   }
   const activated = driver.send({kind: "input", event: {kind: "activate", ...key()}});
   expect(activated.some(e => e.kind === "machine_request")).toBe(false);
   const request = activated.find(e => e.kind === "read_content");
   if (!request || request.kind !== "read_content") throw Error("Missing route for " + id);
   expect(request.path).toBe(path);
   const opened = frame(await deliver_authored(driver, request));
   expect(opened.screen_instance_id).not.toBe(initial.screen_instance_id);
   const back = frame(driver.send({kind: "input", event: {kind: "back", ...key()}}));
   expect(back.screen_instance_id).toBe(initial.screen_instance_id);
   expect(back.focus_id).toBe(id);
  }
 } finally {
  driver.runtime.dispose();
 }
});

for (const [width, height, shape] of [
 [500, 300, "rect"], [800, 480, "rect"], [172, 640, "rect"], [256, 144, "rect"],
 [320, 240, "rect"], [240, 240, "round"], [360, 360, "round"], [640, 172, "rect"],
] as const) {
 it(`distinguishes missing diagnostics from measured zero at ${width} × ${height}`, async () => {
  const viewport = {...config().viewport, width, height, shape,
   orientation: width < height ? "portrait" as const : "landscape" as const};
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport});
  const shift = height < 160 ? 1 : 0;
  const voltage = `n${25 - shift}`;
  try {
   driver.send({kind: "machine_snapshot", snapshot: {...fixture, machine_state: "Unknown",
    network: {connected: true, ip: ""}, sd_present: true,
    power: {...fixture.power, voltage: {...fixture.power.voltage, value: 0}}}});
   const opened = await deliver_authored(driver, request_controller_screen(driver, "cnc", "diagnostics.yaml"));
   expect(opened.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
   const initial = frame(opened);
   expect(node(initial, `n${6 - shift}`).text).toBe("Waiting for status");
   expect(node(initial, `n${19 - shift}.value`).text).toBe("No reading");
   expect(node(initial, `n${22 - shift}.value`).text).toBe("open");
   expect(node(initial, "host_card_present.value").text).toBe("Present");
   expect(node(initial, voltage + ".label").text).toBe("Voltage");
   expect(node(initial, voltage + ".value").text).toBe("0 V");
   for (const [machine_state, validity, unit, expected] of [
    ["unknown", "known", "ampere", "No reading"],
    ["", "stale", "volt", "Stale"],
    ["Idle", "known", "volt", "-2.25 V"],
   ] as const) {
    const changed = driver.send({kind: "machine_snapshot", snapshot: {
     ...fixture, timestamp: 1001 + driver.now, machine_state,
     power: {...fixture.power, voltage: {value: -2.25, observed_at: 0, unit, validity}},
     interface_profile: {...fixture.interface_profile, probe: false},
    }});
    expect(changed.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
    const view = frame(changed);
    expect(node(view, `n${6 - shift}`).text).toBe(machine_state === "Idle" ? "Idle" : "Waiting for status");
    expect(node(view, voltage + ".value").text).toBe(expected);
    expect(view.nodes.some(n => n.id === `n${22 - shift}` || n.id === "host_card_present")).toBe(false);
   }
  } finally { driver.runtime.dispose(); }
 });
}
