// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame } from "./runtime_helpers";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
const viewports = [
 { width: 800, height: 480, shape: "rect", orientation: "landscape" },
 { width: 320, height: 240, shape: "rect", orientation: "landscape" },
 { width: 172, height: 640, shape: "rect", orientation: "portrait" },
 { width: 360, height: 360, shape: "round", orientation: "landscape" },
] as const;
const cases = families.flatMap(family => viewports.map(viewport =>
 [family, viewport.width, viewport.height, viewport] as const));

it.each(cases)("%s at %i × %i keeps the reviewed path and blocks a second Cancel after an uncertain result", async (family, _width, _height, viewport) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, ...viewport } });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: { "job.cancel": true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: "running", path: "/sd/reviewed.nc" }, alarms: [],
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const read = driver.send({ kind: "start", interface_id: family, entry_screen: "cancel-confirm.yaml" })
   .find(effect => effect.kind === "read_content");
  if (!read) throw new Error("Expected Cancel confirmation content request");
  const bytes = new Uint8Array(await Bun.file(new URL(
   `../../../../examples/interface-sets/${family}/cancel-confirm.yaml`, import.meta.url,
  )).arrayBuffer());
  const opened = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
  expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
  const cancel = frame(opened).nodes.find(node => node.a11y.label === "Cancel job now");
  if (!cancel) throw new Error("Expected the Cancel job now button");
  expect(cancel.interaction.enabled).toBe(true);
  driver.send({ kind: "input", event: { kind: "focus", node_id: cancel.id, timestamp: driver.now + 1, source: "button", repeat: false } });
  const submitted = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
  const request = submitted.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Expected one reviewed cancellation request");
  expect(request.intent).toEqual({ kind: "job_cancel", path: "/sd/reviewed.nc" });
  expect(frame(submitted).nodes.some(node => node.text?.includes("Sending cancellation"))).toBe(true);
  const uncertain = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "outcome_unknown",
   result: { ok: false, error: { code: "timeout", message: "Synthetic acknowledgement loss", retryable: false } },
  }));
  expect(uncertain.nodes.some(node => node.text?.includes("Cancellation outcome unknown"))).toBe(true);
  expect(uncertain.nodes.find(node => node.id === cancel.id)?.interaction.enabled).toBe(false);
  const repeated = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
  expect(repeated.some(effect => effect.kind === "machine_request")).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});
