import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type JsonValue, type RenderFrame } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame, load_controller_screen } from "./runtime_helpers";

it.each([[800, 600, "rect"], [172, 640, "rect"], [240, 240, "round"], [480, 220, "rect"]] as const)(
 "shows and clears the Pi touch reconnect message on %i × %i %s displays", async (width, height, shape) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true, input_touch: true},
  viewport: {...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape"}});
 try {
  const path = "shared/device-v1/responsive/input-capabilities.yaml";
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen: path}).find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing input settings request");
  driver.send({kind: "content_loaded", key: request.key, path, bytes: await authored_screen_bytes(request)});
  const shown = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_touch: {message: "Release the touchscreen, then touch again.", device: "usb-port-1", can_save: true, saving: false, candidates: [{id: "1", label: "Panel · usb-port-1", available: true}, {id: "2", label: "Unknown", available: false}]}}}));
  expect(shown.nodes.find(node => node.id === "pi_touch_reconnect_message")?.text).toBe("Release the touchscreen, then touch again.");
  expect(shown.nodes.find(node => node.id === "pi_touch_device")?.text).toBe("Connected · usb-port-1");
  expect(shown.nodes.find(node => node.id === "pi_touch_remember")?.interaction.enabled).toBe(true);
  expect(shown.nodes.find(node => node.id === "pi_touch_select_1")?.interaction.enabled).toBe(false);
  driver.send({kind: "input", event: {kind: "focus", node_id: "pi_touch_scan", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
  const scanned = driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
  expect(scanned.some(effect => effect.kind === "setting_write" && effect.key === "pi_touch.scan" && effect.value === true)).toBe(true);
  const focused = frame(driver.send({kind: "input", event: {kind: "focus", node_id: "pi_touch_select_0", source: "keyboard", timestamp: driver.now + 1, repeat: false}}));
  const choice = focused.nodes.find(node => node.id === "pi_touch_select_0");
  expect(choice?.clip.height).toBe(choice?.bounds.height);
  expect(choice?.bounds.height).toBeGreaterThan(0);
  const chosen = driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
  expect(chosen.some(effect => effect.kind === "setting_write" && effect.key === "pi_touch.select" && effect.value === 0)).toBe(true);
  driver.send({kind: "input", event: {kind: "focus", node_id: "pi_touch_remember", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
  const selected = driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
  expect(selected.some(effect => effect.kind === "setting_write" && effect.key === "pi_touch.remember" && effect.value === true)).toBe(true);
  const warning = "Release the touchscreen, then touch again. Touchscreen selection saved.";
  const combined = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_touch: {message: warning}}}));
  expect(combined.nodes.find(node => node.id === "pi_touch_reconnect_message")?.text).toBe(warning);
  const unknown = "Touch and release the screen to establish its position.";
  const position = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_touch: {message: unknown}}}));
  expect(position.nodes.find(node => node.id === "pi_touch_reconnect_message")?.text).toBe(unknown);
  const ignored = "The previous touch was ignored. Touch again. Touchscreen selection saved.";
  const notice = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_touch: {message: ignored}}}));
  expect(notice.nodes.find(node => node.id === "pi_touch_reconnect_message")?.text).toBe(ignored);
  const cleared = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_touch: {message: ""}}}));
  expect(cleared.nodes.some(node => node.id === "pi_touch_reconnect_message")).toBe(false);
 } finally { driver.runtime.dispose(); }
});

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
    status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0, printer: true, cnc: false, laser: false, plotter: false, lathe: false,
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

it.each([[256, 144, "rect"], [640, 172, "rect"], [360, 360, "round"], [172, 640, "rect"], [800, 600, "rect"]] as const)(
 "keeps focus in the changed input group on %i × %i %s displays", async (width, height, shape) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY,
  viewport: {...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape"}});
 try {
  const path = "shared/device-v1/responsive/input-capabilities.yaml";
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen: path}).find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing input settings request");
  driver.send({kind: "content_loaded", key: request.key, path, bytes: await authored_screen_bytes(request)});
  for (const device of ["keyboard", "touch", "pointer", "buttons", "encoder", "joystick", "gamepad"]) {
   const auto = "input_" + device;
   const off = auto + "_unavailable";
   driver.send({kind: "input", event: {kind: "focus", node_id: auto + "_available", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
   const moved = driver.send({kind: "input", event: {kind: "focus_move", direction: "right", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
   expect(frame(moved).focus_id).toBe(off);
   expect(moved.some(effect => effect.kind === "setting_write")).toBe(false);
   for (const [value, selected, focused, text] of [["unavailable", off, auto, "[Off]"], ["auto", auto, off, "[Auto]"]] as const) {
    const changed = driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
    expect(changed.filter(effect => effect.kind === "setting_write")).toEqual([{kind: "setting_write", key: "inputs." + device, value}]);
    const current = frame(changed);
    expect(current.focus_id).toBe(focused);
    const choice = current.nodes.find(node => node.id === selected);
    expect(choice?.text).toBe(text);
    expect(choice?.interaction.enabled).toBe(false);
    for (const id of [focused, auto + "_status"]) {
     const node = current.nodes.find(item => item.id === id);
     expect(node?.clip.height).toBeGreaterThan(0);
     expect(node?.clip.height).toBe(node?.bounds.height);
    }
   }
  }
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["directional", "linear"] as const)("moves from Keyboard On to the intended Touchscreen choice with %s input", async mode => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 480, height: 480 } });
 try {
  const path = "shared/device-v1/responsive/input-capabilities.yaml";
  const request = driver.send({ kind: "start", interface_id: "printer", entry_screen: path }).find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing input capability settings");
  driver.send({ kind: "content_loaded", key: request.key, path, bytes: await authored_screen_bytes(request) });
  driver.send({ kind: "input", event: { kind: "focus", node_id: "input_keyboard_available", source: "button", timestamp: driver.now + 1, repeat: false } });
  for (const direction of ["right", "down"] as const) {
   const event = mode === "directional" ? { kind: "focus_move" as const, direction } : { kind: "focus_next" as const };
   const effects = driver.send({ kind: "input", event: { ...event, timestamp: driver.now + 1, repeat: false, source: "button" } });
   expect(effects.some(effect => effect.kind === "setting_write")).toBe(false);
   const target = direction === "right" ? "input_keyboard_unavailable" : mode === "directional" ? "input_touch_unavailable" : "input_touch_available";
   expect(frame(effects).focus_id).toBe(target);
  }
  const changed = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
  expect(changed.filter(effect => effect.kind === "setting_write")).toEqual([
   { kind: "setting_write", key: "inputs.touch", value: mode === "directional" ? "unavailable" : "available" },
  ]);
 } finally {
  driver.runtime.dispose();
 }
});
