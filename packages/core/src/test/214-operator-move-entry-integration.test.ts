// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, failure, type CoreEffect, type InputEvent, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { deliver_authored, deliver_bytes, config, Driver, frame, load_controller_screen, path_matches, screen } from "./runtime_helpers";

const cases = [
 [700, 300, "rect", false, "x"],
 [800, 480, "rect", true, "x"],
 [900, 360, "rect", true, "linear"],
 [700, 300, "rect", false, "linear"],
 [800, 480, "rect", true, "linear"],
 [600, 450, "rect", true, "linear"],
 [560, 440, "rect", true, "linear"],
 [640, 172, "rect", false, "linear"],
 [172, 640, "rect", false, "linear"],
 [360, 360, "round", false, "linear"],
] as const;

function axisFrame(effects: readonly CoreEffect[]): RenderFrame {
 if (!effects.some(effect => effect.kind === "render")) {
  throw new Error(`Jog route produced no frame: ${JSON.stringify(effects)}`);
 }
 return frame(effects);
}

it("uses the configured Z identifier in Reference axes and machine status", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button" });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { home: true }, configured_axes: { Z: "lift" },
  axes: { lift: { value: 12, unit: "mm", observed_at: 1000, validity: "known" } },
  homed: { lift: "known_homed" }, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
 };
 const load = async (effects: readonly CoreEffect[]) => {
  const read = effects.find(effect => effect.kind === "read_content");
  if (!read) throw new Error("Missing mapped-axis screen read");
  const source = new URL(`../../../../examples/interface-sets/printer/${read.path}`, import.meta.url);
  const bytes = new Uint8Array(await Bun.file(source).arrayBuffer());
  return frame(await deliver_bytes(driver, read, bytes));
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const homing = frame(await load_controller_screen(driver, "printer", "homing.yaml", "shared/machine-v1/common/homing.yaml"));
  expect(homing.nodes.some(node => node.text === "Z referenced")).toBe(true);
  const home = homing.nodes.find(node => node.a11y.label === "Reference Z");
  if (!home) throw new Error("Missing mapped Reference Z control");
  driver.send({ kind: "input", event: { kind: "focus", node_id: home.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const activated = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(activated.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "home", axes: ["lift"] }]);
  const request = activated.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Missing homing request");
  const pending = frame(activated);
  expect(pending.nodes.some(node => node.text === "Request pending.")).toBe(true);
  expect(pending.nodes.find(node => node.a11y.label === "Reference Z")?.interaction.enabled).toBe(false);
  const status = await load(driver.send({ kind: "navigate", target: "status.yaml", mode: "replace" }));
  expect(status.nodes.some(node => node.text === "12 mm")).toBe(true);
  const reopened = await load(driver.send({ kind: "navigate", target: "homing.yaml", mode: "push" }));
  expect(reopened.nodes.some(node => node.text === "Request pending.")).toBe(true);
  const denied = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "not_sent",
   result: failure("fixture_denied", "Simulated host denied homing"),
  }));
  expect(denied.nodes.some(node => node.text === "Request not sent")).toBe(true);
  expect(denied.nodes.some(node => node.text === "Z referenced")).toBe(true);
  expect(denied.nodes.find(node => node.a11y.label === "Reference Z")?.interaction.enabled).toBe(true);
  driver.send({ kind: "input", event: { kind: "back", source: "button", timestamp: driver.now + 1, repeat: false } });
  const disconnected = frame(driver.send({ kind: "machine_snapshot",
   snapshot: { ...snapshot, connection_state: "disconnected", timestamp: 1001 } }));
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  expect(disconnected.nodes.some(node => node.text === "12 mm")).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each([
 ["universal-small", 360, 360, "round", false],
 ["universal-large", 800, 480, "rect", false],
 ["cnc", 800, 480, "rect", true],
] as const)("%s exposes firmware verification in Connection on the appropriate host", async (family,width,height,shape,target_pi) => {
 const viewport = { ...config().viewport, width, height, shape };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport, capabilities: { target_pi } });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { "query.firmware_identity": true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: "idle" }, alarms: [],
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const opening = driver.send({ kind: "start", interface_id: family, entry_screen: "connection.yaml" });
  const read = opening.find(effect => effect.kind === "read_content");
  if (!read) throw new Error("Missing Connection screen read");
  const file = new URL(`../../../../examples/interface-sets/${family}/connection.yaml`, import.meta.url);
  const bytes = new Uint8Array(await Bun.file(file).arrayBuffer());
  const opened = frame(await deliver_bytes(driver, read, bytes));
  const check = opened.nodes.find(node => node.a11y.label === "Check controller firmware");
  if (target_pi) {
   expect(check).toBeUndefined();
   return;
  }
  if (!check) throw new Error("Missing controller firmware check");
  expect(opened.nodes.some(node => node.text === "XY map or rotary available")).toBe(false);
  expect(opened.nodes.some(node => node.text === "Unknown")).toBe(false);
  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: check.id, source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe(check.id);
  const result = driver.send({ kind: "input", event: {
   kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false,
  } });
  expect(result.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "query", query_kind: "firmware_identity" }]);
  const confirmed = frame(driver.send({ kind: "machine_snapshot",
   snapshot: { ...snapshot, capabilities: { ...snapshot.capabilities, move_absolute_xy: true } } }));
  expect(confirmed.nodes.some(node => node.text === "XY map or rotary available")).toBe(true);
  const rotary = frame(driver.send({ kind: "machine_snapshot",
   snapshot: { ...snapshot, capabilities: { ...snapshot.capabilities, "jog.rotary": true } } }));
  expect(rotary.nodes.some(node => node.text === "XY map or rotary available")).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(cases.filter(([width]) => width !== 172))("Universal Large Move axes at %i × %i (%s) exposes controls from Prepare (roomy %p, X identifier %s)", async (width, height, shape, roomy, x_id) => {
 const viewport = { ...config().viewport, width, height, shape };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport });
 const source = new URL("../../../../examples/interface-sets/universal-large/", import.meta.url);
 const axis = { value: 20, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const z_id = x_id === "x" ? "z" : "lift";
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true }, axes: { [x_id]: axis, y: { ...axis, value: -7 }, [z_id]: { ...axis, value: 0 } },
  ...(x_id === "x" ? {} : { configured_axes: { X: x_id, Y: "y", Z: z_id } }),
  configured_axis_limits: { [x_id]: { max_feed_rate: 120 }, [z_id]: { max_feed_rate: 30 } },
  outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
 };
 /** Resolve the requested package content without bypassing normal navigation. */
 const load = async (effects: readonly CoreEffect[], path: string) => {
  const request = effects.find(effect => effect.kind === "read_content" && path_matches(effect.path, path));
  if (!request || request.kind !== "read_content") throw new Error(`Expected content request for ${path}`);
  return deliver_authored(driver, request);
 };
 /** Focus and activate the authored control using panel-button events. */
 const activate = (rendered: RenderFrame, label: string) => {
  const button = rendered.nodes.find(node => label === "jog_distance_mode" ? node.id === label : node.a11y.label === label);
  if (!button) throw new Error(`Missing ${label} action`);
  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: button.id, source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe(button.id);
  return driver.send({ kind: "input", event: {
   kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false,
  } });
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const prepare = frame(await load(driver.send({
   kind: "start", interface_id: "universal-large", entry_screen: "prepare.yaml",
  }), "prepare.yaml"));
  const opening = activate(prepare, "Move axes");
  expect(opening.some(effect => effect.kind === "machine_request")).toBe(false);
  const motion = frame(await load(opening, "motion.yaml"));
  expect(motion.nodes.some(node => node.id === "motion_xy_wheel.pad")).toBe(roomy);
  expect(motion.nodes.some(node => node.id === "motion_z_control")).toBe(roomy);
  expect(motion.nodes.some(node => node.a11y.label === "Absolute move")).toBe(true);
  expect(motion.nodes.some(node => node.a11y.label === "Jog A")).toBe(false);
  if (roomy) {
   for (const step of [0.1, 1, 10]) {
    for (const direction of ["Raise", "Lower"]) {
     expect(motion.nodes.find(node => node.a11y.label === `${direction} Z by ${step} mm`)?.interaction.enabled).toBe(true);
    }
   }
   const result = activate(motion, "Raise Z by 1 mm");
   expect(result.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
    .toEqual([{ kind: "jog", axis: z_id, delta: 1, feed_rate: 30 }]);
   const wheel = motion.nodes.find(node => node.id === "motion_xy_wheel.pad");
   if (!wheel) throw new Error("Missing XY wheel");
   expect(wheel.clip.width).toBe(wheel.bounds.width);
   expect(wheel.clip.height).toBe(wheel.bounds.height);
   const vertical = motion.nodes.find(node => node.id === "motion_z_control");
   if (!vertical) throw new Error("Missing vertical jog controls");
   for (const [letter, reading] of [["x", "20 mm"], ["y", "-7 mm"], ["z", "0 mm"]] as const) {
    const value = motion.nodes.find(node => node.id === `motion_position_${letter}`);
    if (!value) throw new Error(`Missing position for ${letter}`);
    expect(value.text).toBe(reading);
    expect(value.bounds.x).toBeGreaterThanOrEqual(vertical.bounds.x + vertical.bounds.width);
    expect(value.clip.width).toBeGreaterThan(0);
    expect(value.clip.width).toBe(value.bounds.width);
    expect(value.clip.height).toBe(value.bounds.height);
   }
   expect(motion.nodes.some(node => node.id === "motion_position_a")).toBe(false);
   const x = wheel.bounds.x + wheel.bounds.width * 0.73;
   const y = wheel.bounds.y + wheel.bounds.height * 0.5;
   const touch = (kind: "pointer_down" | "pointer_up") => driver.send({
    kind: "input", event: { kind, id: 1, x, y, source: "pointer", timestamp: driver.now + 1, repeat: false } as InputEvent,
   });
   expect([...touch("pointer_down"), ...touch("pointer_up")]
    .flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
    .toEqual([{ kind: "jog", axis: x_id, delta: 0.1, feed_rate: 120 }]);
  } else {
   expect(motion.nodes.some(node => node.a11y.label === "Raise Z by 1 mm")).toBe(false);
   const opening_axis = activate(motion, "Jog X");
   const editor = axisFrame(await load(opening_axis, "jog-axis.yaml"));
   const steps = editor.nodes.filter(node => /^Jog X [−+](0\.1|1|10) mm$/u.test(node.a11y.label ?? ""));
   expect(steps).toHaveLength(6);
   expect(steps.every(node => node.interaction.enabled)).toBe(true);
   const gamepad = (event: { kind: "joystick"; x: number; y: number; pressed: boolean } | { kind: "focus_next" }, elapsed: number, repeat = false) => driver.send({
    kind: "input", event: { ...event, source: "joystick", timestamp: driver.now + elapsed, repeat },
   }, elapsed);
   const deflection = gamepad({ kind: "joystick", x: 1, y: 0, pressed: false }, 1);
   const held = gamepad({ kind: "focus_next" }, 350, true);
   expect(frame(deflection).focus_id).not.toBe(frame(held).focus_id);
   const neutral = gamepad({ kind: "joystick", x: 0, y: 0, pressed: false }, 1);
   const late = gamepad({ kind: "focus_next" }, 150, true);
   for (const effect of [...neutral, ...late]) {
    if (effect.kind === "render") expect(frame([effect]).focus_id).toBe(frame(held).focus_id);
   }
   expect([...deflection, ...held, ...neutral, ...late].some(effect => effect.kind === "machine_request")).toBe(false);
   for (const step of steps) {
    expect(step.bounds.width).toBeGreaterThanOrEqual(28);
    expect(step.bounds.height).toBeGreaterThanOrEqual(28);
    expect(step.clip.width).toBe(step.bounds.width);
    expect(step.clip.height).toBe(step.bounds.height);
   }
   for (const distance of [0.1, 1, 10]) {
    for (const direction of [-1, 1]) {
     const sign = direction < 0 ? "−" : "+";
     const result = activate(editor, `Jog X ${sign}${distance} mm`);
     expect(result.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
      .toEqual([{ kind: "jog", axis: x_id, delta: direction * distance, feed_rate: 120 }]);
    }
   }
   const opening_exact = activate(editor, "jog_distance_mode");
   expect(opening_exact.some(effect => effect.kind === "machine_request")).toBe(false);
   const exact = frame(opening_exact);
   expect(exact.focus_id).toBe("jog_distance_mode");
   const field = exact.nodes.find(node => node.a11y.label === "X signed distance (mm)");
   if (!field) throw new Error("Missing exact distance field");
   driver.send({ kind: "input", event: {
    kind: "focus", node_id: field.id, source: "keyboard", timestamp: driver.now + 1, repeat: false,
   } });
   driver.send({ kind: "input", event: {
    kind: "text", text: "-1.25", edit_mode: "replace", source: "keyboard", timestamp: driver.now + 1, repeat: false,
   } });
   const committed = driver.send({ kind: "input", event: {
    kind: "key", key: "Enter", modifiers: [], pressed: true, source: "keyboard", timestamp: driver.now + 1, repeat: false,
   } });
   expect(committed.some(effect => effect.kind === "machine_request")).toBe(false);
   const exact_result = activate(frame(committed), "Move by distance");
   expect(exact_result.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
    .toEqual([{ kind: "jog", axis: x_id, delta: -1.25, feed_rate: 120 }]);
   const steps_again = frame(activate(frame(committed), "jog_distance_mode"));
   expect(steps_again.focus_id).toBe("jog_distance_mode");
   expect(steps_again.nodes.find(node => node.id === "jog_distance_mode")?.a11y.label).toBe("Enter X");
   const exact_again = frame(activate(steps_again, "jog_distance_mode"));
   expect(exact_again.nodes.find(node => node.a11y.label === "Move by distance")?.interaction.enabled).toBe(true);
   const too_slow = frame(driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, configured_axis_limits: { [x_id]: { max_feed_rate: 0.0000005 } },
   } }));
   expect(too_slow.nodes.find(node => node.a11y.label === "Move by distance")?.interaction.enabled).toBe(false);
   activate(frame(driver.send({ kind: "machine_snapshot", snapshot })), "jog_distance_mode");
   const paused = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, job: { state: "paused" } } }));
   const paused_steps = paused.nodes.filter(node => /^Jog X [−+](0\.1|1|10) mm$/u.test(node.a11y.label ?? ""));
   expect(paused_steps).toHaveLength(6);
   expect(paused_steps.every(node => !node.interaction.enabled)).toBe(true);
   // Opening an editor or replacing an old draft never authorizes motion.
   const paused_editor = frame(activate(paused, "jog_distance_mode"));
   const preset_request = activate(paused_editor, "Draft preset");
   const loaded_preset = await load(preset_request, "jog-axis.yaml");
   expect([...preset_request, ...loaded_preset].some(effect => effect.kind === "machine_request")).toBe(false);
   const preset = axisFrame(loaded_preset);
   expect(preset.nodes.find(node => node.a11y.label === "X signed distance (mm)")?.value).toBe(0.1);
   expect(preset.nodes.find(node => node.a11y.label === "Move by distance")?.interaction.enabled).toBe(false);
   const idle = driver.send({ kind: "machine_snapshot", snapshot });
   expect(idle.some(effect => effect.kind === "machine_request")).toBe(false);
   const reviewed = activate(frame(idle), "Move by distance");
   expect(reviewed.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
    .toEqual([{ kind: "jog", axis: x_id, delta: 0.1, feed_rate: 120 }]);
  }
 } finally {
  driver.runtime.dispose();
 }
});

it.each([
 ["lathe", 360, 360, "round"],
 ["universal-large", 640, 172, "rect"],
 ["universal-small", 172, 640, "rect"],
] as const)("%s exposes mapped rotary degree steps at %i × %i", async (family, width, height, shape) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width, height, shape } });
 const source = new URL(`../../../../examples/interface-sets/${family}/`, import.meta.url);
 const position = { value: 44, unit: "degree", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1001, status_observed_at: 1000,
  capabilities: { jog: true, "jog.rotary": true }, axes: { turn: position },
  configured_axes: { C: "turn" }, status_machine_axes: { turn: position },
  configured_axis_limits: { turn: { min: -45, max: 45, max_feed_rate: 25 } },
  outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
 };
 const load = async (effects: readonly CoreEffect[], path: string) => {
  const request = effects.find(effect => effect.kind === "read_content" && path_matches(effect.path, path));
  if (!request || request.kind !== "read_content") throw new Error(`Expected content request for ${path}`);
  return axisFrame(await deliver_authored(driver, request));
 };
 const activate = (rendered: RenderFrame, label: string) => {
  const button = rendered.nodes.find(node => label === "jog_distance_mode" ? node.id === label : node.a11y.label === label);
  if (!button) throw new Error(`Missing ${label}`);
  driver.send({ kind: "input", event: { kind: "focus", node_id: button.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const motion = await load(driver.send({ kind: "start", interface_id: family, entry_screen: "motion.yaml" }), "motion.yaml");
  const editor = await load(activate(motion, "Jog C"), "jog-axis.yaml");
  const steps = editor.nodes.filter(node => /^Jog C [−+](0\.1|1|10) °$/u.test(node.a11y.label ?? ""));
  expect(steps).toHaveLength(6);
  expect(steps.find(node => node.a11y.label === "Jog C +10 °")?.interaction.enabled).toBe(false);
  expect(steps.filter(node => node.interaction.enabled)).toHaveLength(5);
  const moved = activate(editor, "Jog C −1 °");
  expect(moved.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "jog", axis: "turn", delta: -1, feed_rate: 25 }]);
  const opened = activate(editor, "jog_distance_mode");
  expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
  const exact = frame(opened);
  expect(exact.focus_id).toBe("jog_distance_mode");
  expect(exact.nodes.some(node => node.text === "Move C by (°)")).toBe(true);
  const field = exact.nodes.find(node => node.a11y.label === "C signed distance (configured units)");
  if (!field) throw new Error("Missing exact rotary distance field");
  driver.send({ kind: "input", event: { kind: "focus", node_id: field.id, source: "keyboard", timestamp: driver.now + 1, repeat: false } });
  driver.send({ kind: "input", event: { kind: "text", text: "-1.25", edit_mode: "replace", source: "keyboard", timestamp: driver.now + 1, repeat: false } });
  const committed = driver.send({ kind: "input", event: { kind: "key", key: "Enter", modifiers: [], pressed: true, source: "keyboard", timestamp: driver.now + 1, repeat: false } });
  expect(committed.some(effect => effect.kind === "machine_request")).toBe(false);
  const applied = activate(frame(committed), "Move by distance");
  expect(applied.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "jog", axis: "turn", delta: -1.25, feed_rate: 25 }]);
  const steps_again = frame(activate(exact, "jog_distance_mode"));
  expect(steps_again.focus_id).toBe("jog_distance_mode");
  expect(steps_again.nodes.find(node => node.id === "jog_distance_mode")?.a11y.label).toBe("Enter C");
  const stale = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 2000, status_observed_at: 2000 } }));
  expect(stale.nodes.find(node => node.a11y.label === "Jog C −1 °")?.interaction.enabled).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each([
 ["universal-large", 800, 480, "rect"],
 ["universal-small", 360, 360, "round"],
 ["universal-small", 172, 640, "rect"],
 ...["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa", "smoothie-glcd", "universal"]
  .map(family => [family, 172, 640, "rect"] as const),
] as const)("%s at %i px disarms Absolute move when its target context changes", async (family, width, height, shape) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "cross",
  viewport: { ...config().viewport, width, height, shape } });
 const source = new URL(`../../../../examples/interface-sets/${family}/absolute-move.yaml`, import.meta.url);
 const snapshot = (timestamp: number): MachineSnapshot => {
  const measured = (value: number, unit: string) => ({ value, unit, observed_at: timestamp, validity: "known" as const });
  return {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: timestamp + 1, status_observed_at: timestamp,
   configured_axes: { X: "slide", Y: "cross_slide" },
   configured_axis_limits: { slide: { min: 0.03, max: 99.97, max_feed_rate: 150 },
    cross_slide: { min: 0, max: 100, max_feed_rate: 90 } },
   status_work_axes: { slide: measured(10, "mm"), cross_slide: measured(20, "mm") },
   status_machine_axes: { slide: measured(20, "mm"), cross_slide: measured(40, "mm") },
   work_offset: measured(1, "index"), capabilities: { move_absolute_xy: true },
   axes: {}, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
  };
 };
 const send = (event: InputEvent): readonly CoreEffect[] => driver.send({ kind: "input", event });
 const arm = (rendered: RenderFrame): RenderFrame => {
  const button = rendered.nodes.find(node => node.a11y.label === "Arm or disarm one tap to move");
  if (!button?.interaction.enabled) throw new Error("Missing enabled map arming control");
  send({ kind: "focus", node_id: button.id, source: "button", timestamp: driver.now + 1, repeat: false });
  const activated = send({ kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false });
  expect(activated.some(effect => effect.kind === "machine_request")).toBe(false);
  return frame(activated);
 };
 const tap = (rendered: RenderFrame): readonly CoreEffect[] => {
  const map = rendered.nodes.find(node => node.a11y.label === "XY work position preview");
  if (!map) throw new Error("Missing work area in the armed frame");
  const x = map.bounds.x + map.bounds.width * 0.96;
  const y = map.bounds.y + map.bounds.height * 0.96;
  const pointer = { id: 1, x, y, source: "touch", repeat: false } as const;
  expect(send({ ...pointer, kind: "pointer_down", timestamp: driver.now + 1 })
   .some(effect => effect.kind === "machine_request")).toBe(false);
  return send({ ...pointer, kind: "pointer_up", timestamp: driver.now + 1 });
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot: snapshot(1) });
  const opening = driver.send({ kind: "start", interface_id: family, entry_screen: "absolute-move.yaml" });
  const read = opening.find(effect => effect.kind === "read_content");
  if (!read) throw new Error("Missing Absolute move screen read");
  let shown = frame(await deliver_bytes(driver, read, await Bun.file(source).bytes()));
  if (family === "universal-large") {
   expect(shown.nodes.some(node => node.text === "G54 · X10 Y20 mm")).toBe(true);
  }
  const editor = shown.nodes.find(node => node.a11y.label === "Edit target coordinates");
  if (!editor) throw Error("Missing coordinate editor");
  send({ kind: "focus", node_id: editor.id, source: "button", timestamp: driver.now + 1, repeat: false });
  const toggle = () => send({ kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false });
  const opened = toggle();
  const fields = frame(opened).nodes;
  for (const [axis, value] of [["X", 10], ["Y", 20]] as const) {
   const field = fields.find(node => node.id === "absolute_entry_" + axis.toLowerCase());
   const label = fields.find(node => node.text === axis);
   if (!field || !label) throw Error("Missing target or label for " + axis);
   expect(field.value).toBe(value);
   expect(label.clip.width).toBeGreaterThan(0);
   expect(label.clip.x + label.clip.width).toBeLessThanOrEqual(field.bounds.x);
  }
  expect(fields.some(node => node.text === "mm")).toBe(true);
  const closed = toggle();
  expect([...opened, ...closed].some(effect => effect.kind === "machine_request")).toBe(false);
  shown = frame(closed);
  expect(shown.nodes.some(node => node.id === "absolute_entry_x")).toBe(false);
  const changes: readonly Partial<MachineSnapshot>[] = [
   { machine_state: "Jog" }, { connection_state: "disconnected" }, { session_id: 2 },
   { capabilities: { move_absolute_xy: false } }, { job: { state: "running" } },
   { status_observed_at: 0 },
  ];
  for (const change of changes) {
   const armed = arm(shown);
   expect(armed.nodes.some(node => node.text === "Disarm tap move")).toBe(true);
   const changed = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot(driver.now + 1), ...change } }));
   expect(changed.nodes.some(node => node.text === "Disarm tap move")).toBe(false);
   expect(tap(armed).some(effect => effect.kind === "machine_request")).toBe(false);
   shown = frame(driver.send({ kind: "machine_snapshot", snapshot: snapshot(driver.now + 1) }));
   expect(shown.nodes.some(node => node.text === "Disarm tap move")).toBe(false);
  }
  const moving = tap(arm(shown));
  const move = moving.find(effect => effect.kind === "machine_request");
  expect(move?.intent).toEqual({ kind: "move_absolute_xy", feed_rate: 90,
   absolute_target: { x: 99.97, y: 0, session_id: 1, work_offset: 1, origin_x: 10, origin_y: 20 } });
  if (!move) throw new Error("Expected one armed move request");
  const uncertain = frame(driver.send({ kind: "machine_completed", key: move.key, delivery_state: "outcome_unknown",
   result: failure("timeout", "Synthetic controller reply lost") }));
  expect(uncertain.nodes.some(node => node.text === "Move outcome uncertain")).toBe(true);
  expect(tap(uncertain).some(effect => effect.kind === "machine_request")).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["universal", "printer", "cnc", "plotter", "laser", "lathe", "marlin", "smoothie-glcd", "prusa", "universal-small", "universal-large"] as const)("%s movement controls fit the minimum roomy rectangle", async family => {
 const viewport = { ...config().viewport, width: 560, height: 440, shape: "rect" as const };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport });
 const axis = { value: 20, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = { session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true }, axes: { x: axis, y: axis, z: axis }, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [] };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const opening = driver.send({ kind: "start", interface_id: family, entry_screen: "motion.yaml" });
  const read = opening.find(effect => effect.kind === "read_content");
  if (!read || read.kind !== "read_content") throw new Error("Missing movement screen read");
  const source = new URL(`../../../../examples/interface-sets/${family}/motion.yaml`, import.meta.url);
  const motion = frame(await deliver_bytes(driver, read, new Uint8Array(await Bun.file(source).arrayBuffer())));
  const wheel = motion.nodes.find(node => node.id === "motion_xy_wheel.pad");
  if (family === "lathe") expect(wheel).toBeUndefined();
  else {
   if (!wheel) throw new Error("Missing XY wheel");
   expect(wheel.clip.width).toBe(wheel.bounds.width);
   expect(wheel.clip.height).toBe(wheel.bounds.height);
  }
  for (const direction of ["Raise", "Lower"]) for (const step of [0.1, 1, 10]) {
   const control = motion.nodes.find(node => node.a11y.label === `${direction} Z by ${step} mm`);
   if (!control) throw new Error(`Missing ${direction} Z by ${step} mm`);
   expect(control.interaction.enabled).toBe(true);
   expect(control.clip.width).toBe(control.bounds.width);
   expect(control.clip.height).toBe(control.bounds.height);
  }
 } finally { driver.runtime.dispose(); }
});

it("opens exact axis entry directly from the roomy movement wheel without moving the machine", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 600, height: 450 } });
 const axis = { value: 20, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = { session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true }, axes: { x: axis, y: axis, z: axis }, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [] };
 const load = async (effects: readonly CoreEffect[]) => {
  const request = effects.find(effect => effect.kind === "read_content");
  if (!request || request.kind !== "read_content") throw new Error("Missing screen read");
  return deliver_authored(driver, request);
 };
 const activate = (rendered: RenderFrame, label: string) => {
  const control = rendered.nodes.find(node => node.a11y.label === label);
  if (!control) throw new Error(`Missing ${label} action`);
  driver.send({ kind: "input", event: { kind: "focus", node_id: control.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const motion = frame(await load(driver.send({ kind: "start", interface_id: "universal-large", entry_screen: "motion.yaml" })));
  const request = activate(motion, "Exact move");
  expect(request.some(effect => effect.kind === "machine_request")).toBe(false);
  const exact = frame(await load(request));
  expect(exact.nodes.some(node => node.a11y.label === "X signed distance (mm)")).toBe(true);
  expect(exact.nodes.some(node => node.a11y.label === "Exact Y")).toBe(true);
  const other = activate(exact, "Exact Y");
  expect(other.some(effect => effect.kind === "machine_request")).toBe(false);
  const y = frame(await load(other));
  const field = y.nodes.find(node => node.a11y.label === "Y signed distance (mm)");
  if (!field) throw new Error("Missing exact Y distance input");
  driver.send({ kind: "input", event: { kind: "focus", node_id: field.id, source: "keyboard", timestamp: driver.now + 1, repeat: false } });
  driver.send({ kind: "input", event: { kind: "text", text: "-1.25", edit_mode: "replace", source: "keyboard", timestamp: driver.now + 1, repeat: false } });
  const committed = driver.send({ kind: "input", event: { kind: "key", key: "Enter", modifiers: [], pressed: true, source: "keyboard", timestamp: driver.now + 1, repeat: false } });
  expect(committed.some(effect => effect.kind === "machine_request")).toBe(false);
  const move = activate(frame(committed), "Move by distance");
  expect(move.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "jog", axis: "y", delta: -1.25, feed_rate: 300 }]);
  const back = driver.send({ kind: "input", event: { kind: "back", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(back.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(back).nodes.some(node => node.id === "motion_xy_wheel.pad")).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it("uses configured speed limits in generated fine and coarse movement screens", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button" });
 const axis = { value: 20, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = { session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true }, axes: { x: axis }, configured_axis_limits: { x: { max_feed_rate: 40 } },
  outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [] };
 const load = async (effects: readonly CoreEffect[]) => {
  const request = effects.find(effect => effect.kind === "read_content");
  if (!request || request.kind !== "read_content") throw new Error("Missing movement screen read");
  return frame(await deliver_authored(driver, request));
 };
 const activate = (rendered: RenderFrame, label: string) => {
  const control = rendered.nodes.find(node => node.a11y.label === label || node.text === label);
  if (!control) throw new Error(`Missing ${label} control`);
  expect(control.interaction.enabled).toBe(true);
  driver.send({ kind: "input", event: { kind: "focus", node_id: control.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const fine = await load(driver.send({ kind: "start", interface_id: "universal-large", entry_screen: "move-axis.yaml" }));
  const moved = activate(fine, "X +0.01 mm");
  expect(moved.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "jog", axis: "x", delta: 0.01, feed_rate: 40 }]);
  const request = moved.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Missing fine movement request");
  const completed = frame(driver.send({ kind: "machine_completed", key: request.key, delivery_state: "acknowledged", result: { ok: true, value: null } }));
  const coarse = await load(activate(completed, "Coarse · 1 mm"));
  const travel = activate(coarse, "X +1 mm");
  expect(travel.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "jog", axis: "x", delta: 1, feed_rate: 40 }]);
 } finally { driver.runtime.dispose(); }
});

it.each(["universal", "printer", "cnc", "plotter", "laser", "lathe", "marlin", "smoothie-glcd", "prusa", "universal-small", "universal-large"] as const)("%s keeps Exact and Absolute move reachable on the minimum roomy screen", async family => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 560, height: 440 } });
 const axis = { value: 20, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = { session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true }, axes: { x: axis, y: axis, z: axis }, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [] };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const effects = driver.send({ kind: "start", interface_id: family, entry_screen: "motion.yaml" });
  const read = effects.find(effect => effect.kind === "read_content");
  if (!read || read.kind !== "read_content") throw new Error("Missing movement screen read");
  const source = new URL(`../../../../examples/interface-sets/${family}/motion.yaml`, import.meta.url);
  const shown = frame(await deliver_bytes(driver, read, new Uint8Array(await Bun.file(source).arrayBuffer())));
  for (const label of ["Exact move", "Absolute move"]) {
   const control = shown.nodes.find(node => node.a11y.label === label);
   if (!control) throw new Error(`Missing ${label} action`);
   expect(control.clip.width).toBe(control.bounds.width);
   expect(control.clip.height).toBe(control.bounds.height);
   const focused = frame(driver.send({ kind: "input", event: { kind: "focus", node_id: control.id, source: "button", timestamp: driver.now + 1, repeat: false } }));
   expect(focused.focus_id).toBe(control.id);
  }
 } finally { driver.runtime.dispose(); }
});

it("keeps all configured exact-axis choices reachable after resizing to a narrow screen", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 600, height: 450 } });
 const axis = { value: 20, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = { session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true }, axes: { x: axis, y: axis, z: axis, a: axis, b: axis, c: axis }, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [] };
 const load = async (effects: readonly CoreEffect[]) => {
  const request = effects.find(effect => effect.kind === "read_content");
  if (!request || request.kind !== "read_content") throw new Error("Missing screen read");
  return frame(await deliver_authored(driver, request));
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const motion = await load(driver.send({ kind: "start", interface_id: "universal-large", entry_screen: "motion.yaml" }));
  const exact = motion.nodes.find(node => node.a11y.label === "Exact move");
  if (!exact) throw new Error("Missing Exact move");
  driver.send({ kind: "input", event: { kind: "focus", node_id: exact.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  await load(driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } }));
  const narrow = frame(driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width: 160, height: 320 } }));
  for (const axis_name of ["Y", "Z", "A", "B", "C"]) {
   const choice = narrow.nodes.find(node => node.a11y.label === `Exact ${axis_name}`);
   if (!choice) throw new Error(`Missing exact axis ${axis_name}`);
   const focused = frame(driver.send({ kind: "input", event: { kind: "focus", node_id: choice.id, source: "button", timestamp: driver.now + 1, repeat: false } }));
   expect(focused.focus_id).toBe(choice.id);
   const revealed = focused.nodes.find(node => node.id === choice.id);
   if (!revealed) throw new Error(`Missing focused axis ${axis_name}`);
   expect(revealed.clip.width).toBe(revealed.bounds.width);
   expect(revealed.clip.height).toBe(revealed.bounds.height);
  }
 } finally { driver.runtime.dispose(); }
});

it("keeps Pause and Stop visible when opening a simulated print on a round display", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 360, height: 360, shape: "round" } });
 try {
  driver.load(screen("origin", [], {session_defaults:{demo_print:"running",filename:"Bracket"}}));
  const opening = driver.send({kind:"navigate",target:"printing.yaml",mode:"push"});
  const request = opening.find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing demo printing screen read");
  const bytes = new Uint8Array(await Bun.file(new URL("../../../../demos/3d-printer/printing.yaml", import.meta.url)).arrayBuffer());
  const shown = frame(await deliver_bytes(driver, request, bytes));
  const pause = shown.nodes.find(node => node.id === "compact-16");
  if (!pause) throw new Error("Missing simulated Pause control");
  expect(pause.a11y.label).toBe("Pause");
  expect(pause.clip.width).toBe(pause.bounds.width);
  expect(pause.clip.height).toBe(pause.bounds.height);
  const stop = shown.nodes.find(node => node.id === "compact-18");
  if (!stop) throw new Error("Missing simulated Stop control");
  expect(stop.a11y.label).toBe("Stop…");
  expect(stop.clip.width).toBe(stop.bounds.width);
  expect(stop.clip.height).toBe(stop.bounds.height);
  expect(pause.bounds.height).toBeGreaterThanOrEqual(44);
  expect(stop.bounds.height).toBeGreaterThanOrEqual(44);
  driver.send({ kind: "input", event: { kind: "focus", node_id: pause.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const effects = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(effects.some(effect => effect.kind === "read_content" && effect.path === "paused.yaml")).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it("opens simulated Stop confirmation without a machine request on a round display", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 360, height: 360, shape: "round" } });
 try {
  driver.load(screen("origin", [], {session_defaults:{demo_print:"running",filename:"Bracket"}}));
  const opening = driver.send({kind:"navigate",target:"printing.yaml",mode:"push"});
  const request = opening.find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing demo printing screen read");
  const bytes = new Uint8Array(await Bun.file(new URL("../../../../demos/3d-printer/printing.yaml", import.meta.url)).arrayBuffer());
  const shown = frame(await deliver_bytes(driver, request, bytes));
  const stop = shown.nodes.find(node => node.id === "compact-18");
  if (!stop) throw new Error("Missing simulated Stop control");
  expect(stop.a11y.label).toBe("Stop…");
  driver.send({ kind: "input", event: { kind: "focus", node_id: stop.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const effects = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(effects.some(effect => effect.kind === "read_content" && effect.path === "stop-confirm.yaml")).toBe(true);
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
 } finally { driver.runtime.dispose(); }
});

it("shows the demo idle state on a short rectangular dashboard", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 256, height: 144, shape: "rect" } });
 try {
  const opening = driver.send({ kind: "start", interface_id: "demo", entry_screen: "home.yaml" });
  const request = opening.find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing demo dashboard screen read");
  const bytes = new Uint8Array(await Bun.file(new URL("../../../../demos/3d-printer/home.yaml", import.meta.url)).arrayBuffer());
  const shown = frame(await deliver_bytes(driver, request, bytes));
  expect(shown.nodes.some(node => node.text === "No job" && node.clip.width === node.bounds.width && node.clip.height === node.bounds.height)).toBe(true);
  for (const label of ["Print", "Prepare", "Tune", "Settings"]) expect(shown.nodes.some(node => node.a11y.label === label)).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it("keeps the simulated cancellation result visible on the compact dashboard", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 256, height: 144, shape: "rect" } });
 const load = async (effects: readonly CoreEffect[]) => {
  const request = effects.find(effect => effect.kind === "read_content");
  if (!request || request.kind !== "read_content") throw new Error("Missing demo screen read");
  const source = new URL(`../../../../demos/3d-printer/${request.path}`, import.meta.url);
  return frame(await deliver_bytes(driver, request, new Uint8Array(await Bun.file(source).arrayBuffer())));
 };
 try {
  driver.load(screen("origin", [], {session_defaults:{demo_print:"running",filename:"Bracket"}}));
  const confirmation = await load(driver.send({kind:"navigate",target:"stop-confirm.yaml",mode:"push"}));
  const stop = confirmation.nodes.find(node => node.id === "compact-16");
  if (!stop) throw new Error("Missing simulated cancellation action");
  expect(stop.a11y.label).toBe("Stop simulated job");
  driver.send({ kind: "input", event: { kind: "focus", node_id: stop.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const effects = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const home = await load(effects);
  expect(home.nodes.some(node => node.text === "Simulated print cancelled" && node.clip.width === node.bounds.width && node.clip.height === node.bounds.height)).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it("leaves room for four-digit motion values on a 240-pixel round screen", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 240, height: 240, shape: "round" } });
 try {
  const opening = driver.send({ kind: "start", interface_id: "demo", entry_screen: "motion.yaml" });
  const request = opening.find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing demo Motion screen read");
  const bytes = new Uint8Array(await Bun.file(new URL("../../../../demos/3d-printer/motion.yaml", import.meta.url)).arrayBuffer());
  const shown = frame(await deliver_bytes(driver, request, bytes));
  const acceleration = shown.nodes.find(node => node.id.startsWith("input-") && (node.a11y.label === "Acceleration mm per second squared" || node.a11y.label === "Accel mm/s²"));
  if (!acceleration) throw new Error("Missing acceleration input");
  // Chromium needs 90 px inside the field for 1000 with this theme and its affordance.
  expect(acceleration.bounds.width).toBeGreaterThanOrEqual(92);
  expect(acceleration.clip.width).toBe(acceleration.bounds.width);
 } finally { driver.runtime.dispose(); }
});

it("reveals the full acceleration input when focused on a 160-pixel round screen", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 160, height: 160, shape: "round" } });
 try {
  const opening = driver.send({ kind: "start", interface_id: "demo", entry_screen: "motion.yaml" });
  const request = opening.find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing demo Motion screen read");
  const bytes = new Uint8Array(await Bun.file(new URL("../../../../demos/3d-printer/motion.yaml", import.meta.url)).arrayBuffer());
  const shown = frame(await deliver_bytes(driver, request, bytes));
  const acceleration = shown.nodes.find(node => node.id.startsWith("input-") && (node.a11y.label === "Acceleration mm per second squared" || node.a11y.label === "Accel mm/s²"));
  if (!acceleration) throw new Error("Missing acceleration input");
  const focused = frame(driver.send({ kind: "input", event: { kind: "focus", node_id: acceleration.id, source: "button", timestamp: driver.now + 1, repeat: false } }));
  const revealed = focused.nodes.find(node => node.id === acceleration.id);
  if (!revealed) throw new Error("Missing focused acceleration input");
  expect(focused.focus_id).toBe(acceleration.id);
  expect(revealed.bounds.width).toBeGreaterThanOrEqual(92);
  expect(revealed.clip.width).toBe(revealed.bounds.width);
  expect(revealed.clip.height).toBe(revealed.bounds.height);
 } finally { driver.runtime.dispose(); }
});

it("keeps the demo Prepare notice and navigation readable on a 240-pixel round screen", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 240, height: 240, shape: "round" } });
 try {
  const opening = driver.send({ kind: "start", interface_id: "demo", entry_screen: "prepare.yaml" });
  const request = opening.find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing demo Prepare screen read");
  const bytes = new Uint8Array(await Bun.file(new URL("../../../../demos/3d-printer/prepare.yaml", import.meta.url)).arrayBuffer());
  const shown = frame(await deliver_bytes(driver, request, bytes));
  expect(shown.nodes.some(node => node.text === "Demo prep")).toBe(true);
  expect(shown.nodes.some(node => node.text === "No commands")).toBe(true);
  const home = shown.nodes.find(node => node.a11y.label === "Home");
  if (!home) throw new Error("Missing demo Home control");
  expect(home.clip.width).toBe(home.bounds.width);
  expect(home.clip.height).toBe(home.bounds.height);
 } finally { driver.runtime.dispose(); }
});

it("opens simulated exact entry directly from the demo printer wheel", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 800, height: 480 } });
 const load = async (effects: readonly CoreEffect[]) => {
  const request = effects.find(effect => effect.kind === "read_content");
  if (!request || request.kind !== "read_content") throw new Error("Missing demo screen read");
  const source = new URL(`../../../../demos/3d-printer/${request.path}`, import.meta.url);
  const delivered = await deliver_bytes(driver, request, new Uint8Array(await Bun.file(source).arrayBuffer()));
  if (!delivered.some(effect=>effect.kind==="render")) throw new Error(JSON.stringify({path:request.path,delivered,error:driver.runtime.get_snapshot().last_error}));
  return frame(delivered);
 };
 try {
  const move = await load(driver.send({ kind: "start", interface_id: "demo", entry_screen: "move.yaml" }));
  const exact = move.nodes.find(node => node.a11y.label === "Exact move");
  if (!exact) throw new Error("Missing demo Exact move action");
  driver.send({ kind: "input", event: { kind: "focus", node_id: exact.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const open = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(open.some(effect => effect.kind === "machine_request")).toBe(false);
  const precise = await load(open);
  expect(precise.nodes.some(node => node.text === "Go to position (mm)")).toBe(true);
  const compact = frame(driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width: 256, height: 144 } }));
  const compact_editor = compact.nodes.find(node => node.id === "demo_exact_x");
  if (!compact_editor) throw new Error("Missing compact demo position editor");
  expect(compact_editor.clip.height).toBe(compact_editor.bounds.height);
  const compact_y = compact.nodes.find(node => node.a11y.label === "Exact Y");
  if (!compact_y) throw new Error("Missing compact demo axis selector");
  const compact_focus = frame(driver.send({ kind: "input", event: { kind: "focus", node_id: compact_y.id, source: "button", timestamp: driver.now + 1, repeat: false } }));
  expect(compact_focus.focus_id).toBe(compact_y.id);
  const revealed_y = compact_focus.nodes.find(node => node.id === compact_y.id);
  if (!revealed_y) throw new Error("Missing focused compact demo axis selector");
  expect(revealed_y.clip.height).toBe(revealed_y.bounds.height);
  const roomy = frame(driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width: 800, height: 480 } }));
  const y = roomy.nodes.find(node => node.a11y.label === "Exact Y");
  if (!y) throw new Error("Missing demo Exact Y action");
  driver.send({ kind: "input", event: { kind: "focus", node_id: y.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const select_y = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(select_y.some(effect => effect.kind === "machine_request")).toBe(false);
  const y_editor = await load(select_y);
  expect(y_editor.nodes.some(node => node.id === "demo_exact_y")).toBe(true);
  const back = driver.send({ kind: "input", event: { kind: "back", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(back.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(back).nodes.some(node => node.id === "demo_xy_wheel")).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it.each(["cnc","laser","lathe","marlin","plotter","printer","prusa","smoothie-glcd","universal","universal-large","universal-small"])(
 "keeps Reference Z scoped through the %s jog and homing routes",async family=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:800,height:480}});
 const reading={value:0,unit:"mm",observed_at:1,validity:"known" as const};
 const snapshot:MachineSnapshot={
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1,
  capabilities:{home:true,jog:true},configured_axes:{X:"linear",Z:"lift"},axes:{linear:reading,lift:reading},
  homed:{linear:"known_homed",lift:"known_unhomed"},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],
 };
 const press=(node_id:string)=>{
  driver.send({kind:"input",event:{kind:"focus",node_id,timestamp:driver.now+1,source:"button",repeat:false}});
  return driver.send({kind:"input",event:{kind:"activate",timestamp:driver.now+1,source:"button",repeat:false}});
 };
 const open=async (effects:readonly CoreEffect[])=>{
  expect(effects.some(e=>e.kind==="machine_request")).toBe(false);
  const read=effects.find(e=>e.kind==="read_content");
  if(!read)throw Error("Missing axis route");
  expect(read.screen_arguments).toMatchObject({axis:"z"});
  return frame(await deliver_authored(driver,read));
 };
 try{
  driver.send({kind:"machine_snapshot",snapshot});
  const read=driver.send({kind:"start",interface_id:family,entry_screen:"entry.yaml"}).find(e=>e.kind==="read_content");
  if(!read)throw Error("Missing test entry");
  const entry=screen("axis-entry",[{id:"choose-axis",kind:"button",text:"Z",events:{activate:[
   {kind:"navigate",target:"jog-axis.yaml",mode:"push",arguments:{axis:"z"}},
  ]}}]);
  driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes:new TextEncoder().encode(JSON.stringify(entry))});
  const jog=await open(press("choose-axis"));
  expect(jog.nodes.find(n=>n.id==="n38")?.text).toBe("Reference Z");
  const reference=await open(press("n38"));
  expect(reference.nodes.some(n=>n.text==="Reference X")).toBe(false);
  const action=family==="universal-large"?"n31":family==="universal-small"?"n14":"n15";
  expect(reference.nodes.find(n=>n.id===action)?.text).toBe("Reference Z");
  const request=press(action);
  expect(request.flatMap(e=>e.kind==="machine_request"?[e.intent]:[])).toEqual([{kind:"home",axes:["lift"]}]);
 }finally{driver.runtime.dispose();}
});

it.each(["Idle","Run"])("keeps the original 480 square Back target during a delayed reference query in %s",async machine_state=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:480,height:480}});
 const tap=(x:number,y:number)=>(["pointer_down","pointer_up"] as const).flatMap(kind=>driver.send({
  kind:"input",event:{kind,id:1,x,y,timestamp:driver.now+1,source:"touch",repeat:false},
 }));
 try{
  driver.send({kind:"machine_snapshot",snapshot:{session_id:1,connection_state:"connected",machine_state,
   timestamp:1,capabilities:{"query.homing":true,home:true},axes:{x:{value:0,unit:"mm",observed_at:1,validity:"known"}},
   outputs:{},temperatures:{},job:{state:"idle"},alarms:[]}});
  const initial=frame(await load_controller_screen(driver,"cnc","homing.yaml","shared/machine-v1/common/homing.yaml"));
  // The navigation row gained a separate Home. The old Refresh point now lies in the idle gap.
  if(machine_state==="Idle"){
   expect(tap(240,438).some(e=>e.kind==="machine_request"||e.kind==="read_content")).toBe(false);
   expect(driver.runtime.get_snapshot().stack_depth).toBe(2);
  }
  const refresh=initial.nodes.find(n=>n.id==="n29");
  if(!refresh)throw Error("Missing reference query");
  const x=refresh.bounds.x+refresh.bounds.width/2,y=refresh.bounds.y+refresh.bounds.height/2;
  const asked=tap(x,y);
  const requests=asked.filter(e=>e.kind==="machine_request");
  expect(requests.map(e=>e.intent)).toEqual([{kind:"query",query_kind:"homing"}]);
  const pending=frame([...asked].reverse());
  expect(pending.nodes.find(n=>n.id==="n29")?.text).toBe("Checking…");
  for(const id of ["n4","n28","n29","operator-Home",...(machine_state==="Run"?["n30"]:[])]){
   const before=initial.nodes.find(n=>n.id===id),after=pending.nodes.find(n=>n.id===id);
   if(!before||!after)throw Error("Missing fixed reference control "+id);
   expect(after.bounds).toEqual(before.bounds);
   expect(after.clip).toEqual(before.clip);
  }
  expect(tap(x,y).some(e=>e.kind==="machine_request")).toBe(false);
  const back=tap(80,436);
  expect(back.some(e=>e.kind==="machine_request"||e.kind==="read_content")).toBe(false);
  expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
  const late=driver.send({kind:"machine_completed",key:requests[0]!.key,delivery_state:"acknowledged",result:{ok:true,value:null}},500);
  expect(late.some(e=>e.kind==="machine_request"||e.kind==="read_content")).toBe(false);
  expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
 }finally{driver.runtime.dispose();}
});

it("dates only the matching reference reply and forgets it on controller replacement",async ()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:480,height:480}});
 const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1,
  capabilities:{"query.homing":true,home:true},axes:{x:{value:0,unit:"mm",observed_at:1,validity:"known"}},
  outputs:{},temperatures:{},job:{state:"idle"},alarms:[]};
 const check=()=>{
  driver.send({kind:"input",event:{kind:"focus",node_id:"n29",timestamp:driver.now+1,source:"button",repeat:false}});
  const effects=driver.send({kind:"input",event:{kind:"activate",timestamp:driver.now+1,source:"button",repeat:false}});
  const request=effects.find(e=>e.kind==="machine_request");
  if(!request)throw Error("Reference query was not issued");
  return request.key;
 };
 const label=(effects:readonly CoreEffect[])=>frame(effects).nodes.find(n=>n.id==="n5")?.text;
 try{
  driver.send({kind:"machine_snapshot",snapshot});
  expect(label(await load_controller_screen(driver,"cnc","homing.yaml","shared/machine-v1/common/homing.yaml"))).toBe("No check yet");
  const answer=driver.send({kind:"machine_completed",key:check(),result:{ok:true,value:{axes:{x:{value:1}}}},delivery_state:"acknowledged"},500);
  expect(label(answer)).toBe("Checked now");
  expect(label(driver.send({kind:"tick"},2000))).toBe("Checked 2 s ago");
  const failed=driver.send({kind:"machine_completed",key:check(),result:failure("timeout","Synthetic missing reply"),delivery_state:"outcome_unknown"},1100);
  expect(label(failed)).toBe("Checked 3 s ago");
  const key=check();
  expect(label(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,session_id:2}}))).toBe("No check yet");
  const late=driver.send({kind:"machine_completed",key,delivery_state:"acknowledged",result:{ok:true,value:null}},200);
  expect(label(late)).toBe("No check yet");
 }finally{driver.runtime.dispose();}
});

it.each([160, 240])("keeps the demo speed and flow limits visible on a %i px round panel", async size => {
 const driver = new Driver({
  registry: COMPONENT_REGISTRY, controls:"two_button",
  viewport:{...config().viewport, width:size, height:size, shape:"round"},
 });
 try {
  driver.load(screen("origin", [], {session_defaults:{speed:300, flow:150}}));
  const opening = driver.send({kind:"navigate", target:"speed-flow.yaml", mode:"push"});
  const request = opening.find(effect => effect.kind === "read_content");
  if (!request) throw Error("Missing speed and flow screen");
  const path = new URL("../../../../demos/3d-printer/speed-flow.yaml", import.meta.url);
  const loaded = await deliver_bytes(driver, request, new Uint8Array(await Bun.file(path).arrayBuffer()));
  expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
  const view = frame(loaded);
  for (const [label, field, value] of [["compact-14","demo_adjust_speed","300"],["compact-15","demo_adjust_flow","150"]] as const) {
   const caption = view.nodes.find(node => node.id === label);
   const input = view.nodes.find(node => node.id === field);
   if (!caption || !input) throw Error("Missing demo percentage row");
   expect(caption.clip).toEqual(caption.bounds);
   expect(caption.bounds.x + caption.bounds.width).toBeLessThan(input.bounds.x);
   expect(input.text).toBe(value);
   expect(input.bounds.width).toBeGreaterThanOrEqual(74);
   expect(input.clip).toEqual(input.bounds);
  }
  const focus = driver.send({kind:"input", event:{kind:"focus",node_id:"demo_adjust_flow",source:"button",timestamp:driver.now+1,repeat:false}});
  expect(focus.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(focus).focus_id).toBe("demo_adjust_flow");
 } finally {
  driver.runtime.dispose();
 }
});

it("keeps rotary-axis actions reachable by touch scroll and physical focus on a round panel", async () => {
 const driver = new Driver({
  registry: COMPONENT_REGISTRY,
  controls: "two_button",
  viewport: { ...config().viewport, width: 360, height: 360, shape: "round" },
 });
 const angle = { value: 40, unit: "degree", observed_at: 1000, validity: "known" as const };
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true, "jog.rotary": true }, axes: { a: angle },
  work_axes: { a: angle }, machine_axes: { a: angle }, outputs: {}, temperatures: {},
  job: { state: "idle" }, alarms: [],
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const entryRequest = driver.send({ kind: "start", interface_id: "laser", entry_screen: "entry.yaml" })
   .find(effect => effect.kind === "read_content");
  if (!entryRequest) throw Error("Missing rotary-axis test entry");
  const entry = screen("rotary-scroll-entry", [{
   id: "open-rotary-axis", kind: "button", text: "Move rotary axis",
   events: { activate: [{ kind: "navigate", target: "move-axis.yaml", mode: "push",
    arguments: { axis: "a", mode: "coarse" } }] },
  }], { extensions: { "smoothie:requires-controller": true } });
  driver.send({ kind: "content_loaded", key: entryRequest.key, path: entryRequest.path,
   bytes: new TextEncoder().encode(JSON.stringify(entry)) });
  driver.send({ kind: "input", event: {
   kind: "focus", node_id: "open-rotary-axis", source: "button", timestamp: driver.now + 1, repeat: false,
  } });
  const opening = driver.send({ kind: "input", event: {
   kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false,
  } });
  expect(opening.some(effect => effect.kind === "machine_request")).toBe(false);
  const moveRequest = opening.find(effect => effect.kind === "read_content");
  if (!moveRequest) throw Error("Missing rotary-axis move route");
  expect(moveRequest.screen_arguments).toMatchObject({ axis: "a", mode: "coarse" });
  const initial = frame(await deliver_authored(driver, moveRequest));
  const coarseMode = initial.nodes.find(node => node.id === "n30");
  const axisObservations = initial.nodes.find(node => node.id === "n31");
  if (!coarseMode || !axisObservations) throw Error("Missing scrollable rotary-axis actions");
  expect(coarseMode.clip.height).toBeLessThan(coarseMode.bounds.height);

  const touchScroll = frame(driver.send({ kind: "input", event: {
   kind: "scroll", node_id: "n5", dx: 0, dy: 500, source: "touch", timestamp: driver.now + 1, repeat: false,
  } }));
  const visibleObservations = touchScroll.nodes.find(node => node.id === "n31");
  if (!visibleObservations) throw Error("Touch scroll did not reveal Axis observations");
  expect(visibleObservations.clip).toEqual(visibleObservations.bounds);

  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: "n31", source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe("n31");
  expect(focused.nodes.find(node => node.id === "n31")?.clip)
   .toEqual(focused.nodes.find(node => node.id === "n31")?.bounds);
  const openedObservations = driver.send({ kind: "input", event: {
   kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false,
  } });
  expect(openedObservations.some(effect => effect.kind === "machine_request")).toBe(false);
  const observationRequest = openedObservations.find(effect => effect.kind === "read_content");
  if (!observationRequest) throw Error("Axis observations did not open its detail screen");
  await deliver_authored(driver, observationRequest);

  const returned = frame(driver.send({ kind: "input", event: {
   kind: "back", source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(returned.screen_instance_id).toBe(initial.screen_instance_id);
  expect(returned.focus_id).toBe("n31");
  expect(returned.nodes.find(node => node.id === "n31")?.clip)
   .toEqual(returned.nodes.find(node => node.id === "n31")?.bounds);
 } finally {
  driver.runtime.dispose();
 }
});
