// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, failure, type MachineInterfaceProfile, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small"];
const viewports = [
 [320, 240, "rect"], [480, 200, "rect"], [360, 360, "round"], [240, 240, "round"],
 [256, 144, "rect"], [640, 172, "rect"], [800, 480, "rect"],
] as const;
// The 720 × 360 case only exercises the fallback definition outside the advertised workspace sizes.
const workspaces = [[720, 360, "rect"], [600, 400, "rect"], [800, 480, "rect"]] as const;
const devices = Array.from({length: 17}, (_, index) => ({
 kind: "spindle", id: "output_" + index, label: index ? "Head " + index : "",
 unit: index % 2 ? "rpm" : "normalized", role: "", controllable: index !== 1,
}));
const profile: MachineInterfaceProfile = {
 status: "ready", source: "fixture", printer: false, cnc: true, laser: false, plotter: false, lathe: false,
 extruder: false, heated_bed: false, spindle: true, probe: false, fan: false, hotend_output: "", bed_output: "",
 fan_output: "", spindle_output: "output_0", hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "normalized",
 tool_count: 1, unmapped_count: 0, devices,
};

// Each tuple pairs a stable authored button ID with the wire value, including the independent zero request.
const controls = [
 {unit: "rpm", editor: "n10", output: "spindle", off: "n15",
  presets: [["n16", 500], ["n17", 1000], ["n18", 3000], ["n19", 6000]]},
 {unit: "normalized", editor: "n9", output: "spindle-normalized", off: "n21",
  presets: [["n22", 0.1], ["n23", 0.25], ["n24", 0.5], ["n25", 0.75], ["n26", 1]]},
] as const;

/** Drive the real 320 × 240 routes, including the fallback layout of Universal Large. */
function spindle_panel() {
 const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: {...config().viewport, width: 320, height: 240, shape: "rect"}});
 const key = () => ({source: "button" as const, repeat: false, timestamp: driver.now + 1});
 /** Focus must reveal even the final offscreen preset before activation. */
 function activate(node_id: string) {
  const focused = frame(driver.send({kind: "input", event: {kind: "focus", node_id, ...key()}}));
  const control = focused.nodes.find(node => node.id === node_id);
  if (!control) throw Error("Missing spindle control " + node_id);
  expect(focused.focus_id).toBe(node_id);
  expect(control.interaction.enabled).toBe(true);
  expect(control.clip).toEqual(control.bounds);
  return driver.send({kind: "input", event: {kind: "activate", ...key()}});
 }
 return {driver, key, activate};
}

for (const family of families) {
 const local = family === "universal-small" || family === "universal-large";
 const group = ["cnc", "laser", "lathe", "plotter"].includes(family) ? "without-extruder" : "with-extruder";
 const editor_path = local ? "output-setpoint.yaml" : `shared/machine-v1/outputs/${group}/output-setpoint.yaml`;
 for (const {unit, editor, output, off, presets} of controls) {
  it(`${family} separates ${unit} editing, presets and Off at 320 × 240`, async () => {
   const {driver, key, activate} = spindle_panel();
   const output_id = "tool_motor";
   const snapshot: MachineSnapshot = {
    session_id: 1, timestamp: 1000, connection_state: "connected", machine_state: "Idle",
    capabilities: {set_output: false}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"},
    interface_profile: {...profile, spindle_output: output_id, spindle_unit: unit,
     devices: [{kind: "spindle", id: output_id, label: "Tool motor", unit, role: "", controllable: true}]},
   };
   try {
    driver.send({kind: "machine_snapshot", snapshot});
    const loaded = await deliver_authored(driver, request_controller_screen(driver, family, "spindle.yaml"));
    expect(loaded.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
    const locked = frame(loaded);
    expect(locked.nodes.some(n => n.id === "locked-set-output")).toBe(true);
    for (const id of [off, ...presets.map(([id]) => id)]) {
     expect(locked.nodes.find(n => n.id === id)?.interaction.enabled).toBe(false);
    }
    const unlocked = driver.send({kind: "machine_snapshot", snapshot: {
     ...snapshot, timestamp: 1001, capabilities: {set_output: true},
    }});
    expect(unlocked.some(e => e.kind === "machine_request" || e.kind === "read_content")).toBe(false);
    const menu = frame(unlocked);
    expect(menu.nodes.some(n => n.id === "locked-set-output")).toBe(false);
    expect(menu.nodes.some(n => n.id === (editor === "n9" ? "n10" : "n9"))).toBe(false);
    if (unit === "rpm" && family !== "universal-large") {
     const ids: string[] = [editor, off, ...presets.map(([id]) => id)];
     const grid = menu.nodes.filter(node => ids.includes(node.id));
     expect(grid.map(node => node.id)).toEqual(ids);
     for (const node of grid) {
      expect(node.clip).toEqual(node.bounds);
      expect(node.bounds.height).toBeGreaterThanOrEqual(family === "universal-small" ? 28 : 46);
     }
     for (const [left, right] of [[0, 1], [2, 3], [4, 5]] as const) {
      const a = grid[left]!.bounds;
      const b = grid[right]!.bounds;
      expect(a.y).toBe(b.y);
      expect(a.width).toBe(b.width);
      expect(a.x + a.width).toBeLessThan(b.x);
     }
    }
    const edit = activate(editor);
    expect(edit.some(e => e.kind === "machine_request")).toBe(false);
    const read = edit.find(e => e.kind === "read_content");
    if (!read || read.kind !== "read_content") throw Error("Missing numeric spindle editor");
    expect(read.path).toBe(editor_path);
    expect(read.screen_arguments).toMatchObject({output});
    const opened = await deliver_authored(driver, read);
    expect(opened.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
    expect(frame(opened).screen_instance_id).not.toBe(menu.screen_instance_id);
    const back = frame(driver.send({kind: "input", event: {kind: "back", ...key()}}));
    expect(back.screen_instance_id).toBe(menu.screen_instance_id);
    expect(back.focus_id).toBe(editor);

    for (const [id, value] of [...presets, [off, 0] as const]) {
     const effects = activate(id);
     expect(effects.some(e => e.kind === "read_content")).toBe(false);
     const requests = effects.filter(e => e.kind === "machine_request");
     expect(requests.map(e => e.intent)).toEqual([{kind: "set_output", output_id, unit, value}]);
     const pending = frame(effects);
     expect(pending.nodes.find(n => n.id === off)?.interaction.enabled).toBe(value !== 0);
     for (const [preset] of presets) {
      expect(pending.nodes.find(n => n.id === preset)?.interaction.enabled).toBe(value === 0);
     }
     const denied = driver.send({kind: "machine_completed", key: requests[0]!.key, delivery_state: "not_sent",
      result: failure("fixture_denied", "Simulated spindle output denied")});
     expect(denied.some(e => e.kind === "machine_request")).toBe(false);
     expect(frame(denied).nodes.find(n => n.id === id)?.interaction.enabled).toBe(true);
    }
   } finally { driver.runtime.dispose(); }
  });
 }
}

it.each(families)("%s keeps Off on the selected spindle during a pending preset at 320 × 240", async family => {
 const {driver, activate} = spindle_panel();
 const snapshot: MachineSnapshot = {
  session_id: 1, timestamp: 1000, connection_state: "connected", machine_state: "Idle",
  capabilities: {set_output: true}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"},
  interface_profile: {...profile, devices: devices.slice(0, 2).map(device => ({...device, controllable: true}))},
 };
 try {
  driver.send({kind: "machine_snapshot", snapshot});
  await deliver_authored(driver, request_controller_screen(driver, family, "spindles.yaml"));
  const selected = activate("spindle_open_1");
  expect(selected.some(e => e.kind === "machine_request")).toBe(false);
  const read = selected.find(e => e.kind === "read_content");
  if (!read || read.kind !== "read_content") throw Error("Missing second spindle route");
  expect(read.screen_arguments).toMatchObject({device: "1"});
  const detail = frame(await deliver_authored(driver, read));
  // Both editors target the default spindle. The second spindle must only offer its own RPM controls.
  expect(detail.nodes.some(n => n.id === "n9" || n.id === "n10" || n.id === "n21")).toBe(false);
  expect(detail.nodes.find(n => n.id === "n14")?.text).toBe("output_1");
  const preset = activate("n18");
  expect(preset.flatMap(e => e.kind === "machine_request" ? [e.intent] : []))
   .toEqual([{kind: "set_output", output_id: "output_1", unit: "rpm", value: 3000}]);
  const off = activate("n15");
  expect(off.flatMap(e => e.kind === "machine_request" ? [e.intent] : []))
   .toEqual([{kind: "set_output", output_id: "output_1", unit: "rpm", value: 0}]);
  const pending = frame(off);
  for (const id of ["n15", "n18"]) expect(pending.nodes.find(n => n.id === id)?.interaction.enabled).toBe(false);
 } finally { driver.runtime.dispose(); }
});

for (const family of families) {
 const sizes = family === "universal-large" ? workspaces : family === "universal-small" ? viewports.slice(0, 6) : viewports;
 const target = family === "universal-large" || family === "universal-small" ? "spindle.yaml" :
  ["cnc", "laser", "lathe", "plotter"].includes(family) ? "shared/machine-v1/common/spindle.yaml" :
  "shared/machine-v1/common/spindle-alt.yaml";
 for (const [width, height, shape] of sizes) it(`${family} preserves spindle names and slots at ${width} × ${height}`, async () => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport: {...config().viewport, width, height, shape}});
  const snapshot: MachineSnapshot = {
   session_id: 1, timestamp: 1, connection_state: "connected", machine_state: "Idle", capabilities: {set_output: true},
   axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"}, interface_profile: profile,
  };
  /** Rediscovery must not issue an output request or navigate automatically. */
  function report(interface_profile: MachineInterfaceProfile) {
   const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp: driver.now + 1, interface_profile}});
   expect(effects.filter(effect => ["machine_request", "diagnostic", "read_content"].includes(effect.kind))).toEqual([]);
   return frame(effects).nodes;
  }
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const loaded = await deliver_authored(driver, request_controller_screen(driver, family, "spindles.yaml"));
   expect(loaded.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
   const nodes = frame(loaded).nodes;
   expect(nodes.find(node => node.id === "spindle_links")?.a11y).toMatchObject({role: "region", label: "Spindles"});
   expect(nodes.filter(node => /^spindle_open_\d+$/.test(node.id))).toHaveLength(16);
   expect(nodes.find(node => node.id === "spindle_open_0")?.a11y.label).toBe("output_0");
   expect(nodes.find(node => node.id === "spindle_open_1")?.a11y.label).toBe("Head 1");
   expect(nodes.some(node => node.id === "device_list_status")).toBe(false);
   const disabled = report({...profile, spindle: false});
   expect(disabled.some(node => node.id === "spindle_links" || node.id.startsWith("spindle_open_"))).toBe(false);
   expect(disabled.find(node => node.id === "device_list_status.title")?.text).toBe("Spindles unavailable");
   const empty = report({...profile, devices: []});
   expect(empty.find(node => node.id === "device_list_status.title")?.text).toBe("No spindles available");
   const reordered = report({...profile, devices: devices.slice().reverse()});
   expect(reordered.find(node => node.id === "spindle_open_0")?.a11y.label).toBe("Head 16");
   const node_id = "spindle_open_15";
   const focused = driver.send({kind: "input", event:{kind: "focus", node_id, source: "button", repeat: false, timestamp: driver.now + 1}});
   expect(focused.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
   const last = frame(focused).nodes.find(node => node.id === node_id);
   expect(last?.text).toBe("Head 1");
   expect(last?.interaction.focused).toBe(true);
   expect(last?.clip).toEqual(last?.bounds);
   const activated = driver.send({kind: "input", event:{kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}});
   expect(activated.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
   expect(activated.find(effect => effect.kind === "read_content")).toMatchObject({path: target, screen_arguments: {device: "15"}});
  } finally { driver.runtime.dispose(); }
 });
}
