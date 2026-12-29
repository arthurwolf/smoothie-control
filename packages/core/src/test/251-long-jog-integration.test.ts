// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen, deliver_authored } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-small"];

it.each(families)("%s exposes the full preset action without sending a jog on the long bar", async family => {
 const viewport = { ...config().viewport, width: 640, height: 172, shape: "rect" as const };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true }, axes: { x: { value: 10, unit: "mm", validity: "known", observed_at: 1000 } },
  outputs: {}, temperatures: {}, alarms: [], job: { state: "idle" },
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const steps = frame(await load_controller_screen(driver, family, "jog-axis.yaml", "shared/machine-v1/motion/jog-axis.yaml"));
  const exact = steps.nodes.find(node => node.id === "jog_distance_mode");
  if (!exact) throw Error("Missing distance mode");
  driver.send({ kind: "input", event: { kind: "focus", node_id: exact.id,
   source: "button", timestamp: driver.now + 1, repeat: false } });
  const opened = driver.send({ kind: "input", event: { kind: "activate",
   source: "button", timestamp: driver.now + 1, repeat: false } });
  const preset = frame(opened).nodes.find(node => node.a11y.label === "Draft preset");
  if (!preset) throw Error("Missing preset action");
  expect(preset.clip.height).toBeGreaterThanOrEqual(28);
  expect(preset.clip.height).toBe(preset.bounds.height);
  const x = preset.clip.x + preset.clip.width / 2;
  const y = preset.clip.y + preset.clip.height / 2;
  const tap = (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
   kind: "input", event: { kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false },
  }));
  const request = tap.find(e => e.kind === "read_content");
  if (!request) throw Error("Preset did not reopen the editor");
  const loaded = await deliver_authored(driver, request);
  expect([...opened, ...tap, ...loaded].some(e => e.kind === "machine_request")).toBe(false);
  expect(frame(loaded).nodes.find(node => node.id === "precise_delta_x")?.value).toBe(0.1);
  // A mode change is local even after the operator has committed a signed draft.
  const field = "precise_delta_x";
  const edited = [
   ...driver.send({kind:"input", event:{kind:"focus", node_id:field, source:"keyboard", timestamp:driver.now+1, repeat:false}}),
   ...driver.send({kind:"input", event:{kind:"text", text:"-1.25", edit_mode:"replace", source:"keyboard", timestamp:driver.now+1, repeat:false}}),
   ...driver.send({kind:"input", event:{kind:"key", key:"Enter", modifiers:[], pressed:true, source:"keyboard", timestamp:driver.now+1, repeat:false}}),
  ];
  expect(edited.some(e => e.kind === "machine_request")).toBe(false);
  expect(frame(edited.reverse()).nodes.find(node => node.id === field)?.value).toBe(-1.25);
  for (const precise of [false, true]) {
   const switched = [
    ...driver.send({kind:"input", event:{kind:"focus", node_id:exact.id, source:"button", timestamp:driver.now+1, repeat:false}}),
    ...driver.send({kind:"input", event:{kind:"activate", source:"button", timestamp:driver.now+1, repeat:false}}),
   ];
   expect(switched.some(e => e.kind === "machine_request" || e.kind === "read_content")).toBe(false);
   const view = frame(switched.reverse());
   expect(view.focus_id).toBe(exact.id);
   const draft = view.nodes.find(node => node.id === field);
   if (precise) expect(draft?.value).toBe(-1.25);
   else expect(draft).toBeUndefined();
  }
 } finally {
  driver.runtime.dispose();
 }
});
