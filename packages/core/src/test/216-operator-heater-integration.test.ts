// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, failure, type CoreEffect, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { deliver_authored, config, Driver, frame, path_matches } from "./runtime_helpers";

const layouts = [
 ["prepare.yaml", "Temperature", 360, 360, "round", false],
 ["prepare.yaml", "Temperature", 800, 480, "rect", true],
 ["tune.yaml", "Temperatures", 640, 172, "rect", false],
 ["tune.yaml", "Temperatures", 172, 640, "rect", true],
] as const;
const families = ["cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa", "smoothie-glcd", "universal", "universal-large", "universal-small"] as const;
// universal-large carries no layouts for narrow displays (size classes are pruned per set).
const cases = families.flatMap(family => layouts.filter(layout => family !== "universal-large" || layout[2] !== 172)
 .map(layout => [family, ...layout] as const));

it.each(cases)("%s opens mapped bed presets from %s at %s (%i × %i, %s, extruder %p)", async (family, entry, label, width, height, shape, extruder) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width, height, shape } });
 const source = new URL(`../../../../examples/interface-sets/${family}/`, import.meta.url);
 const profile = {
  status: "ready", source: "fixture", printer: true, cnc: false, laser: false, plotter: false, lathe: false,
  extruder, heated_bed: true, spindle: false, probe: false, fan: false,
  hotend_output: "", bed_output: "plate", fan_output: "", spindle_output: "",
  hotend_unit: "", bed_unit: "celsius", fan_unit: "", spindle_unit: "",
 } as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { set_output: true }, axes: {}, outputs: {},
  temperatures: { plate: { value: 55, unit: "celsius", observed_at: 1000, validity: "known" } },
  targets: { plate: { value: 52, unit: "celsius", observed_at: 1000, validity: "known" } },
  job: { state: "idle" }, alarms: [], interface_profile: profile,
 };

 /** Resolve the package file requested by normal navigation. */
 const load = async (effects: readonly CoreEffect[], path: string): Promise<RenderFrame> => {
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const request = effects.find(effect => effect.kind === "read_content" && path_matches(effect.path, path));
  if (!request || request.kind !== "read_content") throw new Error(`Missing content request for ${path}`);
  return frame(await deliver_authored(driver, request));
 };

 /** Activate the authored control using focused panel-button input. */
 const activate = (rendered: RenderFrame, button_label: string): readonly CoreEffect[] => {
  const button = rendered.nodes.find(node => node.a11y.label === button_label && node.interaction.enabled);
  if (!button) throw new Error(`Missing enabled ${button_label} control`);
  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: button.id, source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe(button.id);
  return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 };

 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  await load(driver.send({ kind: "start", interface_id: family, entry_screen: "home.yaml" }), "home.yaml");
  const origin = await load(driver.send({ kind: "navigate", target: entry, mode: "push" }), entry);
  const temperature = await load(activate(origin, label), "temperature.yaml");
  // Non-printer sets share one temperature screen with the printer sets: the machine profile alone decides.
   const hotend = extruder;
   expect(temperature.nodes.some(node => node.a11y.label === "Hotend")).toBe(hotend);
  const heater = await load(activate(temperature, "Heated bed"), "heater-presets.yaml");
  expect(heater.nodes.some(node => node.text === "55 °C")).toBe(true);
  expect(heater.nodes.some(node => node.kind === "text" && node.text === "52 °C")).toBe(true);
  const effects = activate(heater, "60 °C");
  expect(effects.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_output", output_id: "plate", value: 60, unit: "celsius" }]);
  const request = effects.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Missing heater preset request");
  const pending = frame(effects);
  expect(pending.nodes.some(node => node.text === "Setpoint request pending.")).toBe(true);
  expect(pending.nodes.find(node => node.a11y.label === "60 °C")?.interaction.enabled).toBe(false);
  expect(pending.nodes.find(node => node.a11y.label === "Off")?.interaction.enabled).toBe(true);
  const denied = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "not_sent",
   result: failure("fixture_denied", "Simulated host denied the heater preset"),
  }));
  expect(denied.nodes.some(node => node.text === "Setpoint request not sent.")).toBe(true);
  expect(denied.nodes.some(node => node.text === "55 °C")).toBe(true);
  expect(denied.nodes.find(node => node.a11y.label === "60 °C")?.interaction.enabled).toBe(true);

  const stale_reading = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, temperatures: { plate: { value: 55, unit: "celsius", observed_at: 1000, validity: "stale" } },
  } });
  expect(stale_reading.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(stale_reading).nodes.some(node => node.text === "Stale")).toBe(true);
  expect(frame(stale_reading).nodes.some(node => node.text === "55 °C")).toBe(false);

  const unavailable: MachineSnapshot[] = [
   { ...snapshot, interface_profile: { ...profile, bed_output: "" } },
   { ...snapshot, interface_profile: { ...profile, bed_unit: "pwm" } },
   { ...snapshot, capabilities: {} },
  ];
  for (const observed of unavailable) {
   const changed = driver.send({ kind: "machine_snapshot", snapshot: observed });
   expect(changed.some(effect => effect.kind === "machine_request")).toBe(false);
   expect(frame(changed).nodes.find(node => node.a11y.label === "60 °C")?.interaction.enabled).toBe(false);
   if (observed.interface_profile?.bed_unit !== "celsius") {
    expect(frame(changed).nodes.some(node => node.text === "52 °C" && node.kind === "text")).toBe(false);
   }
  }
  const active = driver.runtime.get_snapshot();
  const disconnected = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, connection_state: "disconnected" } });
  expect(disconnected.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  expect(frame(disconnected).nodes.some(node => node.a11y.label === "60 °C")).toBe(false);
  expect(frame(disconnected).nodes.some(node => node.text === "52 °C")).toBe(false);
  const restored = driver.send({ kind: "machine_snapshot", snapshot });
  expect(driver.runtime.get_snapshot().screen_instance_id).toBe(active.screen_instance_id);
  expect(frame(restored).nodes.find(node => node.a11y.label === "60 °C")?.interaction.enabled).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});
