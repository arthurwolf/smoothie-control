import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame } from "./runtime_helpers";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
const displays = [
 { width: 256, height: 144, shape: "rect" },
 { width: 360, height: 360, shape: "round" },
] as const;
const cases = families.flatMap(family => displays.map(display => [family, display.width, display] as const));

it.each(cases)("%s at %i px reports the latest Software Stop delivery", async (family, _width, display) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, ...display } });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: { stop: true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: "running" }, alarms: [],
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const content = driver.send({ kind: "start", interface_id: family, entry_screen: "stop.yaml" })
   .find(effect => effect.kind === "read_content");
  if (!content) throw new Error("Missing Software Stop source request");
  const bytes = await Bun.file(new URL(`../../../../examples/interface-sets/${family}/stop.yaml`, import.meta.url)).bytes();
  const initial = frame(driver.send({ kind: "content_loaded", key: content.key, path: content.path, bytes }));
  const stop = initial.nodes.find(node => node.a11y.label === "Send stop now");
  if (!stop?.interaction.enabled) throw new Error("Missing enabled Software Stop action");
  driver.send({ kind: "input", event: { kind: "focus", node_id: stop.id, timestamp: driver.now + 1, source: "button", repeat: false } });
  /** Simulate one explicit operator attempt and capture its service request. */
  const submit = () => {
   const effects = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
   const requests = effects.filter(effect => effect.kind === "machine_request");
   expect(requests.map(request => request.intent.kind)).toEqual(["stop"]);
   return requests[0]!.key;
  };
  const older = submit();
  const newest = submit();
  const denied = frame(driver.send({
   kind: "machine_completed", key: newest, delivery_state: "not_sent",
   result: { ok: false, error: { code: "permission_denied", message: "Synthetic refusal", retryable: false } },
  }));
  const refusal = denied.nodes.find(node => node.text === "Stop request not sent.");
  expect(refusal?.bounds.height).toBeGreaterThan(0);
  expect(refusal?.clip.height).toBe(refusal?.bounds.height);
  const late = frame(driver.send({ kind: "machine_completed", key: older, delivery_state: "acknowledged", result: { ok: true, value: null } }));
  expect(late.nodes.some(node => node.text === "Stop request not sent.")).toBe(true);

  const unknown = frame(driver.send({
   kind: "machine_completed", key: submit(), delivery_state: "outcome_unknown",
   result: { ok: false, error: { code: "timeout", message: "Synthetic reply loss", retryable: false } },
  }));
  expect(unknown.nodes.some(node => node.text === "Stop outcome unknown. Check the machine.")).toBe(true);
  const acknowledged = frame(driver.send({
   kind: "machine_completed", key: submit(), delivery_state: "acknowledged", result: { ok: true, value: null },
  }));
  expect(acknowledged.nodes.some(node => node.text === "Stop acknowledged. Verify motion and outputs.")).toBe(true);
  expect(acknowledged.nodes.some(node => node.text === "Reported machine state: Run")).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});
