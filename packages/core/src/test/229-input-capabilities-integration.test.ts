import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type JsonValue, type RenderFrame } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame, load_controller_screen } from "./runtime_helpers";

it.each([false, true])("uses the keyboard declaration and host fallback (host keyboard: %p)", async (keyboard_detected) => {
 const driver = new Driver({
  registry: COMPONENT_REGISTRY, capabilities: keyboard_detected ? {input_keyboard: true} : {},
  viewport: {...config().viewport, width: 800, height: 600},
 });
 try {
  driver.send({kind: "machine_snapshot", snapshot: {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 0,
   capabilities: {set_output: true}, axes: {}, outputs: {}, temperatures: {}, job: {state: "idle"}, alarms: [],
   interface_profile: {
    status: "ready", source: "fixture", printer: true, cnc: false, laser: false, plotter: false, lathe: false,
    extruder: true, heated_bed: false, spindle: false, probe: false, fan: false,
    hotend_output: "nozzle", bed_output: "", fan_output: "", spindle_output: "",
    hotend_unit: "celsius", bed_unit: "", fan_unit: "", spindle_unit: "",
   },
  }});
  const editor = "shared/machine-v1/outputs/with-extruder/output-setpoint.yaml";
  const opened = await load_controller_screen(driver, "printer", editor, editor);
  const has_keyboard_hint = (current: RenderFrame) => current.nodes.some(node => node.text === "Draft · not sent");
  const declare = (keyboard: JsonValue) => frame(driver.send({
   kind: "host_root_changed", root: "settings", value: {inputs: {keyboard}},
  }));
  expect(has_keyboard_hint(frame(opened))).toBe(keyboard_detected);
  const without_keyboard = declare("unavailable");
  expect(has_keyboard_hint(without_keyboard)).toBe(false);
  expect(without_keyboard.nodes.some(node => node.text === "Finish editing to enable Apply.")).toBe(true);
  expect(has_keyboard_hint(declare("available"))).toBe(true);
  expect(has_keyboard_hint(declare("auto"))).toBe(keyboard_detected);
 } finally {
  driver.runtime.dispose();
 }
});

it.each([
 [800, 600, "rect"],
 [172, 640, "rect"],
 [240, 240, "round"],
 [480, 220, "rect"],
] as const)("selects each declaration directly on %i × %i %s displays", async (width, height, shape) => {
 const driver = new Driver({
  registry: COMPONENT_REGISTRY, capabilities: {input_keyboard: false},
  viewport: {...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape"},
 });
 try {
  const path = "shared/device-v1/responsive/input-capabilities.yaml";
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen: path})
   .find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing input settings request");
  const loaded = driver.send({
   kind: "content_loaded", key: request.key, path, bytes: await authored_screen_bytes(request),
  });
  const tap = (current: RenderFrame, id: string) => {
   const node = current.nodes.find(item => item.id === id);
   if (!node) throw new Error(`Missing settings control ${id}`);
   const {x, y, width, height} = node.clip;
   const coords = {x: x + width / 2, y: y + height / 2};
   driver.send({kind: "input", event: {kind: "pointer_down", id: 1, ...coords, source: "pointer", timestamp: driver.now, repeat: false}});
   return driver.send({kind: "input", event: {kind: "pointer_up", id: 1, ...coords, source: "pointer", timestamp: driver.now, repeat: false}});
  };
  let current = frame(loaded);
  expect(current.nodes.find(node => node.id === "input_keyboard")?.interaction.enabled).toBe(false);
  for (const [mode, id, label] of [
   ["available", "input_keyboard_available", "Forced on"],
   ["unavailable", "input_keyboard_unavailable", "Forced off"],
   ["auto", "input_keyboard", "Auto · not detected"],
  ] as const) {
   expect(current.nodes.find(node => node.id === id)?.interaction.enabled).toBe(true);
   const changed = tap(current, id);
   expect(changed).toContainEqual({kind: "setting_write", key: "inputs.keyboard", value: mode});
   current = frame(changed);
   expect(current.nodes.find(node => node.id === id)?.interaction.enabled).toBe(false);
   expect(current.nodes.find(node => node.id === "input_keyboard_status")?.text).toBe(`Keyboard · ${label}`);
  }
  const revealed = frame(driver.send({kind: "input", event: {
   kind: "focus", node_id: "input_gamepad_available", timestamp: driver.now + 1, source: "button", repeat: false,
  }}));
  expect(revealed.focus_id).toBe("input_gamepad_available");
  const heading = revealed.nodes.find(node => node.id === "input_gamepad_status");
  expect(heading?.clip.height).toBeGreaterThan(0);
  expect(heading?.clip.height).toBe(heading?.bounds.height);
 } finally {
  driver.runtime.dispose();
 }
});
