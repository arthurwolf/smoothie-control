// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { operator_displays } from "./operator_displays";
import { config, deliver_authored, Driver, frame } from "./runtime_helpers";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
// Keep the direct-entry checks on Universal Large even outside picker eligibility.
const viewports = [...operator_displays, {id:"320x240",display:config().viewport}];
const cases = families.flatMap(family => viewports.map(({id,display}) => {
 const cancel_id = display.height <= 159 && family !== "universal-large" ? "n9" : "n10";
 return [family,id,display,cancel_id] as const;
}));

it.each(cases)("%s on %s keeps the reviewed path and blocks a second Cancel after an uncertain result", async (family, _id, viewport, cancel_id) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport });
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
  const opened = await deliver_authored(driver, read);
  expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
  const cancel = frame(opened).nodes.find(node => node.id === cancel_id);
  if (!cancel) throw new Error("Expected the Cancel job now button");
  expect(cancel.a11y.label).toBe("Cancel job now");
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
  expect(uncertain.nodes.some(node => node.text?.includes("Cancel not confirmed"))).toBe(true);
  expect(uncertain.nodes.find(node => node.id === cancel.id)?.interaction.enabled).toBe(false);
  const repeated = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
  expect(repeated.some(effect => effect.kind === "machine_request")).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(cases)("%s on %s shows a reported job but refuses to cancel without a verified path", async (family, _id, viewport, cancel_id) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport});
 try {
  driver.send({kind:"machine_snapshot",snapshot:{
   session_id:1,connection_state:"connected",machine_state:"Run",timestamp:1000,capabilities:{"job.cancel":true},
   axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"running",reported_name:"/sd/external.nc"},
  }});
  const read = driver.send({kind:"start",interface_id:family,entry_screen:"cancel-confirm.yaml"}).find(effect=>effect.kind==="read_content");
  if (!read) throw new Error("Missing Cancel confirmation");
  const opened = await deliver_authored(driver,read);
  expect(opened.some(effect=>effect.kind==="machine_request")).toBe(false);
  const nodes = frame(opened).nodes;
  expect(nodes.some(node=>node.text==="Last report · /sd/external.nc")).toBe(true);
  expect(nodes.some(node=>node.text==="Cancel unavailable · file identity unverified")).toBe(true);
  expect(nodes.find(node=>node.id===cancel_id)?.interaction.enabled).toBe(false);
 } finally { driver.runtime.dispose(); }
});
