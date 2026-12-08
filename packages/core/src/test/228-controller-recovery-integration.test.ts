import { expect, it } from "bun:test";
import { failure, type MachineSnapshot } from "@smoothie-control/contracts";
import { Driver, frame, screen } from "./runtime_helpers";

const machine: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 0,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
};
const required_controller = { "smoothie:requires-controller": true };

it("requires recovery before showing a controller interface and initializes it once", () => {
 const driver = new Driver();
 try {
  const opening = driver.load(screen("entry", [
   { kind: "text", id: "entered", bindings: { text: "text(screen.opened ?? 0)" } },
  ], {
   extensions: required_controller,
   on_enter: [{ kind: "set_state", scope: "screen", key: "opened", value: { expr: "(screen.opened ?? 0) + 1" } }],
  }));
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  expect(frame(opening).nodes.some(node => node.id === "entered")).toBe(false);

  const first = driver.send({ kind: "input", event: { kind: "activate", source: "button", repeat: false, timestamp: driver.now } });
  const retry = first.find(effect => effect.kind === "machine_request");
  expect(retry?.intent.kind).toBe("connect");
  if (!retry) throw new Error("Missing controller recovery request");
  const duplicate = driver.send({ kind: "input", event: { kind: "activate", source: "button", repeat: false, timestamp: driver.now } });
  expect(duplicate.some(effect => effect.kind === "machine_request")).toBe(false);

  const failed = driver.send({ kind: "machine_completed", key: retry.key, delivery_state: "not_sent", result: failure("not_connected", "Check the controller cable") });
  expect(frame(failed).nodes.some(node => node.text === "Check the controller cable")).toBe(true);
  const reopened = driver.send({ kind: "machine_snapshot", snapshot: machine });
  expect(frame(reopened).nodes.find(node => node.id === "entered")?.text).toBe("1");
  driver.send({ kind: "machine_snapshot", snapshot: { ...machine, connection_state: "disconnected" } });
  const resumed = driver.send({ kind: "machine_snapshot", snapshot: machine });
  expect(frame(resumed).nodes.find(node => node.id === "entered")?.text).toBe("1");
 } finally {
  driver.runtime.dispose();
 }
});

it("blocks navigation and maintains the task instance when the host repairs the link", () => {
 const driver = new Driver({ capabilities: { controller_recovery_host_setup: true } });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: machine });
  driver.load(screen("entry", [], { extensions: required_controller }));
  driver.load(screen("task", [
   { kind: "text", id: "context", bindings: { text: "text(machine.connection_epoch ?? 0)" } },
   { kind: "text_input", id: "program", value: "", layout: { height: 36 } },
  ], { initial_focus: "program" }));
  const typed = driver.send({ kind: "input", event: {
   kind: "text", text: "draft.gcode", edit_mode: "replace", source: "keyboard", timestamp: driver.now, repeat: false,
  } });
  expect(frame(typed).nodes.find(node => node.id === "program")?.value).toBe("draft.gcode");
  const active = driver.runtime.get_snapshot();
  const interrupted = driver.send({ kind: "machine_snapshot", snapshot: { ...machine, connection_state: "error" } });
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  expect(frame(interrupted).nodes.some(node => node.id === "retry_controller_connection")).toBe(false);
  driver.send({ kind: "input", event: {
   kind: "text", text: "blocked.gcode", edit_mode: "replace", source: "keyboard", timestamp: driver.now, repeat: false,
  } });
  const rejected = driver.runtime.dispatch({ kind: "navigate", target: "another.yaml", mode: "push", now_ms: driver.now });
  expect(rejected.ok).toBe(false);
  const resumed = driver.send({ kind: "machine_snapshot", snapshot: machine });
  const restored = driver.runtime.get_snapshot();
  expect(restored.screen_id).toBe("task");
  expect(restored.screen_instance_id).toBe(active.screen_instance_id);
  expect(restored.stack_depth).toBe(active.stack_depth);
  expect(frame(resumed).nodes.find(node => node.id === "context")?.text).toBe("1");
  expect(frame(resumed).nodes.find(node => node.id === "program")?.value).toBe("draft.gcode");
 } finally {
  driver.runtime.dispose();
 }
});

it("allows offline interfaces without a controller requirement", () => {
 const driver = new Driver();
 try {
  driver.load(screen("offline-demo"));
  expect(driver.runtime.get_snapshot().screen_id).toBe("offline-demo");
 } finally {
  driver.runtime.dispose();
 }
});
