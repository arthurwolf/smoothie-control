// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small"];
const path = "/sd/Fixture  7.nc";
const target = "/sd/Archive/Fixture  7.nc";
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000, job: {state: "unknown"},
 capabilities: {"job.list": true, "job.select": true, "job.move": true, "job.delete": true},
 axes: {}, outputs: {}, temperatures: {}, alarms: [],
 job_listing: {entries: [{kind: "unknown", selectable: true, path}], complete: true},
};

/** Reject any implicit command, including a write emitted by a focus or draft event. */
function passive(effects: readonly CoreEffect[]): readonly CoreEffect[] {
 expect(effects.filter(effect => ["machine_request", "setting_write", "diagnostic"].includes(effect.kind))).toEqual([]);
 return effects;
}

it.each(families)("%s retains the exact reviewed destination and rechecks file authority", async family => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: {...config().viewport, width: 800, height: 480}});
 const key = () => ({source: "keyboard" as const, repeat: false, timestamp: driver.now + 1});
 /** Follow the same focus path as a physical key. */
 function focus(node_id: string): void {
  passive(driver.send({kind: "input", event: {kind: "focus", node_id, ...key()}}));
  expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
 }
 /** Activate only the intended control. */
 function press(node_id: string): readonly CoreEffect[] {
  focus(node_id);
  return driver.send({kind: "input", event: {kind: "activate", ...key()}});
 }
 /** The editor can commit text but never request a move itself. */
 function commit(text: string) {
  focus("destination");
  passive(driver.send({kind: "input", event: {kind: "text", text, edit_mode: "replace", ...key()}}));
  return frame(passive(driver.send({kind: "input", event: {kind: "key", key: "Enter", pressed: true, modifiers: [], ...key()}}))).nodes;
 }
 try {
  driver.send({kind: "machine_snapshot", snapshot});
  await deliver_authored(driver, request_controller_screen(driver, family, "jobs.yaml"));
  passive(driver.send({kind: "input", event: {kind: "select_item", node_id: "controller_files", item_key: path, ...key()}}));
  const read = passive(press("file_manage")).find(effect => effect.kind === "read_content");
  if (!read) throw Error("Missing file actions");
  const source = frame(passive(await deliver_authored(driver, read))).nodes;
  expect(source.find(node => node.id === "edit_source")?.text).toBe(path);
  expect(source.find(node => node.id === "source_caption.text")?.text).toBe("Source");
  expect(source.some(node => node.id === "file_not_selected")).toBe(false);
  passive(press("edit_move"));
  expect(commit("").find(node => node.id === "review_move")?.interaction.enabled).toBe(false);
  const same = commit(path);
  expect(same.find(node => node.id === "review_move")?.interaction.enabled).toBe(false);
  expect(same.find(node => node.id === "move_destination_group.error")?.text).toBe("Choose a destination different from the source.");
  expect(commit(target).find(node => node.id === "review_move")?.interaction.enabled).toBe(true);
  const reviewed = frame(passive(press("review_move"))).nodes;
  expect(reviewed.find(node => node.id === "destination_caption.text")?.text).toBe("Move to");
  expect(reviewed.find(node => node.id === (family === "universal-large" ? "n27" : "n11"))?.text).toBe(target);
  const revoked = frame(passive(driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp: 1001,
   capabilities: {...snapshot.capabilities, "job.move": false}}}))).nodes;
  expect(revoked.find(node => node.id === "confirm_move")?.interaction.enabled).toBe(false);
  expect(revoked.find(node => node.id === "cancel_edit")?.interaction.enabled).toBe(true);
  passive(driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp: 1002}}));
  const sent = press("confirm_move");
  const requests = sent.filter(effect => effect.kind === "machine_request");
  expect(requests.map(effect => effect.intent)).toEqual([{kind: "job_move", path, target}]);
  expect(frame(sent).nodes.find(node => node.id === "file_request_status")?.text).toBe("Waiting for controller");
  const timedOut = driver.send({kind: "machine_completed", key: requests[0]!.key, delivery_state: "outcome_unknown",
   result: {ok: false, error: {code: "timeout", message: "Synthetic timeout", retryable: false}}});
  expect(timedOut.filter(effect => effect.kind === "machine_request")).toEqual([]);
  const after = frame(timedOut).nodes;
  expect(after.some(node => node.text === "Outcome unknown. Reload before retrying.")).toBe(true);
  expect(after.some(node => ["edit_delete", "edit_move", "confirm_move", "confirm_delete"].includes(node.id))).toBe(false);
 } finally { driver.runtime.dispose(); }
});
