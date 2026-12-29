// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, path_matches } from "./runtime_helpers";

const cases = [
 ["printer", 360, 360, "round"], ["universal", 640, 172, "rect"],
 ["universal-small", 172, 640, "rect"], ["universal-large", 800, 480, "rect"],
] as const;

it.each(cases)("%s Live Z uses the configured axis during Hold:0 at %i × %i (%s)", async (family, width, height, shape) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width, height, shape } });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Hold:0", timestamp: 1000,
  capabilities: { babystep: true, "babystep.during_job": true }, configured_axes: { Z: "lift" },
  axes: { lift: { value: 12, unit: "mm", observed_at: 1000, validity: "known" } },
  outputs: {}, temperatures: {}, job: { state: "paused" }, alarms: [],
  interface_profile: {
   status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0, printer: true, cnc: false, laser: false, plotter: false, lathe: false,
   extruder: false, heated_bed: false, spindle: false, probe: false, fan: false,
   hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
   hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
  },
 };

 /** Read the package route requested by normal navigation. */
 const load = async (effects: readonly CoreEffect[], path: string): Promise<RenderFrame> => {
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const request = effects.find(effect => effect.kind === "read_content" && path_matches(effect.path, path));
  if (!request || request.kind !== "read_content") throw new Error(`Missing request for ${path}`);
  return frame(await deliver_authored(driver, request));
 };

 /** Focus and activate a visible panel control. */
 const activate = (rendered: RenderFrame, label: string): readonly CoreEffect[] => {
  const button = rendered.nodes.find(node => node.a11y.label === label && node.interaction.enabled);
  if (!button) throw new Error(`Missing enabled action ${label}`);
  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: button.id, source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe(button.id);
  return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 };

 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const tune = await load(driver.send({ kind: "start", interface_id: family, entry_screen: "tune.yaml" }), "tune.yaml");
  const live_z = await load(activate(tune, "Live Z adjustment"), "babystep.yaml");
  const readout = live_z.nodes.find(node => /^(n6|n7|n23)(\.value)?$/.test(node.id) && node.text === "12 mm");
  if (!readout) throw new Error("Missing mapped Z readout");
  const increase = readout.id === "n23" ? "n27" : readout.id === "n6.value" ? "n10" : "n11";
  expect(live_z.nodes.find(node => node.id === increase)?.a11y.label).toBe("Z +0.01 mm");
  expect(live_z.nodes.some(node => node.text === "Steps may not show here")).toBe(true);
  const effects = activate(live_z, "Z +0.01 mm");
  expect(effects.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_babystep", axis: "lift", delta: 0.01 }]);

  const firstStep = effects.find(effect => effect.kind === "machine_request");
  if (firstStep?.kind !== "machine_request") throw new Error("Missing Live Z request");
  const pending = frame(effects);
  expect(pending.nodes.some(node => node.text === "Request pending.")).toBe(true);
  for (const label of ["Z −0.01 mm", "Z +0.01 mm"]) {
   expect(pending.nodes.find(node => node.a11y.label === label)?.interaction.enabled).toBe(false);
  }
  const settled = driver.send({ kind: "machine_completed", key: firstStep.key,
   delivery_state: "outcome_unknown", result: { ok: false, error: {
    code: "timeout", message: "Simulated loss of acknowledgement", retryable: true,
   } },
  });
  expect(frame(settled).nodes.some(node => node.text === "Delivery not confirmed")).toBe(true);
  expect(frame(settled).nodes.find(node => node.a11y.label === "Z +0.01 mm")?.interaction.enabled).toBe(true);

  const zero = {value: 0, unit: "mm", validity: "known", observed_at: 1000} as const;
  for (const [lift, expected, enabled] of [
   [{...zero, validity: "stale"}, "Stale", false],
   [{...zero, value: null}, "No reading", false],
   [{...zero, unit: "degree"}, "Requires mm", false],
   [zero, "0 mm", true],
  ] as const) {
   const effects = driver.send({kind: "machine_snapshot", snapshot: {
    ...snapshot, axes: {lift, z: {...zero, value: 99}},
   }});
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   const observed = frame(effects);
   expect(observed.nodes.find(node => node.id === readout.id)?.text).toBe(expected);
   expect(observed.nodes.some(node => node.id === "reported-z-step")).toBe(enabled);
   expect(observed.nodes.find(node => node.id === increase)?.interaction.enabled).toBe(enabled);
  }

  const unavailable: MachineSnapshot[] = [
   { ...snapshot, capabilities: { babystep: true } },
   { ...snapshot, timestamp: 0 },
   { ...snapshot, axes: {} },
   { ...snapshot, connection_state: "disconnected" },
  ];
  for (const observed of unavailable) {
   const changed = driver.send({ kind: "machine_snapshot", snapshot: observed });
   expect(changed.some(effect => effect.kind === "machine_request")).toBe(false);
   expect(frame(changed).nodes.find(node => node.a11y.label === "Z +0.01 mm")?.interaction.enabled).toBe(false);
  }

  const alarm = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, machine_state: "Alarm" } });
  expect(alarm.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(alarm).nodes.some(node => node.id === "~alarm.backdrop")).toBe(true);

  const idle: MachineSnapshot = { ...snapshot, machine_state: "Idle", job: { state: "idle" }, capabilities: { z_offset: true } };
  driver.send({ kind: "machine_snapshot", snapshot: idle });
  const calibration = await load(driver.send({ kind: "navigate", target: "leveling.yaml", mode: "push" }), "leveling.yaml");
  const home_offset = await load(activate(calibration, "Home Z offset"), "z-offset.yaml");
  const editor = home_offset.nodes.find(node => node.a11y.label === "Home Z offset in millimetres");
  if (!editor) throw new Error("Missing home offset editor");
  if (family === "universal-large") {
   const group = home_offset.nodes.find(node => node.id === "home_z_offset_group");
   expect(group?.kind).toBe("container");
   expect(group?.clip).toEqual(group?.bounds);
   for (const id of ["n23", "z_offset", "n25", "n26"]) {
    const member = home_offset.nodes.find(node => node.id === id);
    expect(member?.clip).toEqual(member?.bounds);
   }
  }
  expect(home_offset.nodes.find(node => node.a11y.label === "Apply home Z offset")?.interaction.enabled).toBe(false);
  driver.send({ kind: "input", event: {
   kind: "focus", node_id: editor.id, source: "keyboard", timestamp: driver.now + 1, repeat: false,
  } });
  driver.send({ kind: "input", event: {
   kind: "text", text: "-0.7", edit_mode: "replace", source: "keyboard", timestamp: driver.now + 1, repeat: false,
  } });
  const committed = driver.send({ kind: "input", event: {
   kind: "key", key: "Enter", modifiers: [], pressed: true, source: "keyboard", timestamp: driver.now + 1, repeat: false,
  } });
  expect(committed.some(effect => effect.kind === "machine_request")).toBe(false);
  const applied = activate(frame(committed), "Apply home Z offset");
  expect(applied.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_z_offset", value: -0.7 }]);
  const submitted = applied.find(effect => effect.kind === "machine_request");
  if (submitted?.kind !== "machine_request") throw new Error("Missing home offset request");
  const awaiting = frame(applied);
  expect(awaiting.nodes.some(node => node.text === "Request pending.")).toBe(true);
  expect(awaiting.nodes.find(node => node.a11y.label === "Apply home Z offset")?.interaction.enabled).toBe(false);
  const denied = driver.send({ kind: "machine_completed", key: submitted.key,
   delivery_state: "not_sent", result: { ok: false, error: {
    code: "permission_denied", message: "Simulated denial", retryable: false,
   } },
  });
  expect(frame(denied).nodes.some(node => node.text === "Request not sent")).toBe(true);
  expect(frame(denied).nodes.find(node => node.a11y.label === "Apply home Z offset")?.interaction.enabled).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});
