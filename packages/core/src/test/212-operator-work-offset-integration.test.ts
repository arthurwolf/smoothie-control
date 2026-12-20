// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, failure, type CoreEffect, type MachineSnapshot, type RenderFrame, type RenderNode } from "@smoothie-control/contracts";
import { config, Driver, frame, load_authored_screen, request_controller_screen, supported_size } from "./runtime_helpers";

const shared_work_offset = "shared/machine-v1/motion/work-offset.yaml";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
const cases = families.flatMap(family => [[family, 300, 200], [family, 319, 160], [family, 640, 172]] as const)
 .filter(([family, width, height]) => supported_size(family, width, height));

/** Match the six coordinate-system controls without depending on generated node IDs. */
function choices(rendered: RenderFrame) {
 return rendered.nodes.filter(node => /^G5(?:[4-8]|9(?:\.[123])?)(?:, current)?$/u.test(node.a11y.label ?? ""));
}

it.each([
 [800, 480, "rect", "keyboard"],
 [360, 360, "round", "button"],
 [172, 640, "rect", "encoder"],
] as const)("at %i × %i (%s), %s focus exposes configured zero actions from Prepare", async (width, height, shape, input_source) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: { ...config().viewport, width, height, shape, orientation: width < height ? "portrait" : "landscape" } });
 const observation = { value: 12, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { work_offset: true }, configured_axes: { Z: "lift" },
  axes: { lift: observation }, work_axes: { lift: observation },
  outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
  work_offset: { value: 1, unit: "index", observed_at: 1000, validity: "known" },
 };
 /** Resolve content through the same requests used by the panel. */
 const load = async (effects: readonly CoreEffect[], path: string): Promise<RenderFrame> => {
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const request = effects.find(effect => effect.kind === "read_content");
  if (!request) throw new Error(`Missing content request for ${path}`);
  const allowed_paths = path === "work-offset.yaml" ? [path, shared_work_offset] : [path];
  expect(allowed_paths).toContain(request.path);
  return frame(await load_authored_screen(driver, request, shared_work_offset));
 };
 /** Focus and activate the visible authored control through panel input. */
 const activate = (rendered: RenderFrame, label: string): readonly CoreEffect[] => {
  const button = rendered.nodes.find(node => node.a11y.label === label);
  if (!button) throw new Error(`Missing ${label} action`);
  expect(button.interaction.enabled).toBe(true);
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
  const prepare = await load(driver.send({
   kind: "start", interface_id: "printer", entry_screen: "prepare.yaml",
  }), "prepare.yaml");
  const work_origin = await load(activate(prepare, "Work origin"), "work-offset.yaml");
  let confirmation = await load(activate(work_origin, "Set G54 origin…"), "zero-confirm.yaml");
  expect(confirmation.nodes.some(node =>
   node.a11y.label === "Zero G54 X and Z" && node.interaction.enabled)).toBe(false);
  confirmation = frame(driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, configured_axes: { X: "gantry", Y: "cross", Z: "lift" },
   axes: { gantry: observation, cross: observation, lift: observation },
  } }));
  const exposed = new Set<string>();
  for (let step = 0; step < confirmation.nodes.length && exposed.size < 3; step++) {
   const next = driver.send({ kind: "input", event: {
    kind: "focus_next", source: input_source, timestamp: driver.now + 1, repeat: false,
   } });
   expect(next.some(effect => effect.kind === "machine_request")).toBe(false);
   confirmation = frame(next);
   const focused = confirmation.nodes.find(node => node.id === confirmation.focus_id);
   const label = focused?.a11y.label;
   if (!focused || !label?.startsWith("Zero G54")) continue;
   expect(focused.bounds.y).toBeGreaterThanOrEqual(focused.clip.y - 0.02);
   expect(focused.bounds.y + focused.bounds.height).toBeLessThanOrEqual(focused.clip.y + focused.clip.height + 0.02);
   exposed.add(label);
  }
  expect([...exposed].sort()).toEqual(["Zero G54 X and Y", "Zero G54 Z"]);
  // X and Z together belong to a machine without Y, such as a lathe.
  expect(confirmation.nodes.some(node => node.a11y.label === "Zero G54 X and Z")).toBe(false);
  const activation = activate(confirmation, "Zero G54 Z");
  expect(activation.flatMap(effect =>
   effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_work_offset", index: 1, zero_axes: ["lift"] }]);
  const request = activation.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Missing zero-origin request");
  expect(frame(activation).nodes.some(node => node.text === "Request pending.")).toBe(true);
  const denied = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "not_sent",
   result: failure("fixture_denied", "Simulated host denied the zero-origin request"),
  }));
  expect(denied.nodes.some(node => node.text === "Request not sent")).toBe(true);
  expect(denied.nodes.find(node => node.a11y.label === "Zero G54 Z")?.interaction.enabled).toBe(true);
  const disconnected = frame(driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, session_id: 2, connection_state: "disconnected", machine_state: "unknown",
  } }));
  expect(disconnected.nodes.some(node =>
   node.a11y.label === "Zero G54 Z" && node.interaction.enabled)).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each([["lathe", true], ["lathe", false], ["universal-small", true]] as const)("%s with a declared lathe %p offers X and Z together", async (family, declared) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 320, height: 240 } });
 const observation = { value: 12, unit: "mm", observed_at: 1000, validity: "known" } as const;
 try {
  driver.send({ kind: "machine_snapshot", snapshot: {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
   capabilities: { work_offset: true }, configured_axes: { X: "radial", Z: "carriage" },
   ...(declared ? { interface_profile: { lathe: true } } : {}),
   axes: { radial: observation, carriage: observation }, work_axes: { radial: observation, carriage: observation },
   outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
   work_offset: { value: 1, unit: "index", observed_at: 1000, validity: "known" },
  } });
  const content_request = request_controller_screen(driver, family, "zero-confirm.yaml");
  const confirmation = frame(await load_authored_screen(driver, content_request, shared_work_offset));
  const pair = confirmation.nodes.find(node => node.a11y.label === "Zero G54 X and Z");
  if (!pair) throw new Error("Missing the X and Z origin action");
  expect(pair.interaction.enabled).toBe(true);
  expect(confirmation.nodes.find(node => node.a11y.label === "Zero G54 X and Y")?.interaction.enabled ?? false).toBe(false);
  driver.send({ kind: "input", event: { kind: "focus", node_id: pair.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const activation = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(activation.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_work_offset", index: 1, zero_axes: ["radial", "carriage"] }]);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(cases)("%s at %i × %i shows the active frame and gates coordinate system changes", async (family, width, height) => {
 const viewport = { ...config().viewport, width, height };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { work_offset: true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: "idle" }, alarms: [],
  work_offset: { value: 1, unit: "index", observed_at: 1000, validity: "known" },
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const content_request = request_controller_screen(driver, family, "work-offset.yaml");
  const loaded = await load_authored_screen(driver, content_request, shared_work_offset);
  expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
  const rendered = frame(loaded);
  expect(rendered.nodes.some(node => node.text === "Active system: G54")).toBe(true);
  const controls = choices(rendered);
  expect(controls.map(node => node.a11y.label?.replace(", current", ""))).toEqual(["G54", "G55", "G56", "G57", "G58", "G59", "G59.1", "G59.2", "G59.3"]);
  expect([2, 3]).toContain(new Set(controls.map(node => node.bounds.y)).size);
  expect(Math.min(...controls.map(node => node.bounds.width))).toBeGreaterThanOrEqual(40);
  const fully_visible = (node: RenderNode | undefined) => !!node && node.bounds.height > 0 && node.clip.height === node.bounds.height;
  expect(controls.every(fully_visible)).toBe(true);
  expect(controls[0]?.a11y.label).toBe("G54, current");
  const next = controls[5];
  if (!next) throw new Error("Expected the G59 action");
  expect(next.interaction.enabled).toBe(true);
  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: next.id, source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe(next.id);
  expect(fully_visible(focused.nodes.find(node => node.id === next.id))).toBe(true);
  const activation = driver.send({ kind: "input", event: {
   kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false,
  } });
  expect(activation.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_work_offset", index: 6 }]);
  const request = activation.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Missing coordinate-system request");
  const pending = frame(activation);
  expect(pending.nodes.some(node => node.text === "Request pending.")).toBe(true);
  expect(choices(pending).filter(node => !node.a11y.label?.endsWith(", current")).every(node => !node.interaction.enabled)).toBe(true);
  const acknowledged = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "acknowledged",
   result: { ok: true, value: null },
  }));
  expect(acknowledged.nodes.some(node => node.text === "Request accepted")).toBe(true);
  expect(acknowledged.nodes.some(node => node.text === "Active system: G54")).toBe(true);
  // Stale data keeps the authored screen visible. Losing the connection replaces it.
  const stale_effects = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: 1003, machine_state: "unknown",
   work_offset: { value: 1, unit: "index", observed_at: 1000, validity: "stale" },
  } });
  expect(stale_effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const stale = frame(stale_effects);
  expect(stale.nodes.some(node => node.text === "Active system: Unavailable")).toBe(true);
  const stale_controls = choices(stale);
  expect(stale_controls).toHaveLength(9);
  expect(stale_controls.every(node => !node.interaction.enabled)).toBe(true);
  const offline = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, session_id: 2, connection_state: "disconnected", machine_state: "unknown",
  } });
  expect(offline.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  const disconnected = frame(offline);
  expect(disconnected.nodes.some(node => node.a11y.label === "Retry connection")).toBe(true);
  expect(choices(disconnected)).toHaveLength(0);
 } finally {
  driver.runtime.dispose();
 }
});
