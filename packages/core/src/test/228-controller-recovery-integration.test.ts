import { expect, it } from "bun:test";
import { failure, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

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
  expect(frame(opening).nodes.find(node => node.id === "connection_status")?.text).toBe("Controller disconnected");
  expect(frame(opening).nodes.find(node => node.id === "retry_controller_connection")?.a11y.label).toBe("Connect");

  const first = driver.send({ kind: "input", event: { kind: "activate", source: "button", repeat: false, timestamp: driver.now } });
  const retry = first.find(effect => effect.kind === "machine_request");
  expect(retry?.intent.kind).toBe("connect");
  if (!retry) throw new Error("Missing controller recovery request");
  const duplicate = driver.send({ kind: "input", event: { kind: "activate", source: "button", repeat: false, timestamp: driver.now } });
  expect(duplicate.some(effect => effect.kind === "machine_request")).toBe(false);

  const failed = driver.send({ kind: "machine_completed", key: retry.key, delivery_state: "not_sent", result: failure("not_connected", "Check the controller cable") });
  expect(frame(failed).nodes.some(node => node.text === "Check the controller cable")).toBe(true);
  expect(frame(failed).nodes.find(node => node.id === "retry_controller_connection")?.a11y.label).toBe("Retry connection");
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
  expect(frame(interrupted).nodes.find(node => node.id === "connection_status")?.text).toBe("Connection failed");
  const connecting = driver.send({ kind: "machine_snapshot", snapshot: { ...machine, connection_state: "connecting" } });
  expect(frame(connecting).nodes.find(node => node.id === "connection_status")?.text).toBe("Connecting…");
  const closing = driver.send({ kind: "machine_snapshot", snapshot: { ...machine, connection_state: "closing" } });
  expect(frame(closing).nodes.find(node => node.id === "connection_status")?.text).toBe("Disconnecting…");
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

it.each([[256,144],[640,172]] as const)("scrolls recovery and reveals device setup without contacting the controller at %i × %i", (width,height) => {
 const driver = new Driver({capabilities:{controller_recovery_local_setup:true},controls:"two_button",
  viewport:{...config().viewport,width,height,shape:"rect"}});
 try {
  driver.send({kind:"machine_snapshot",snapshot:{...machine,machine_state:"Run",job:{state:"running",path:"/sd/long example program.nc"}}});
  driver.load(screen("entry",[],{extensions:required_controller}));
  const lost=driver.send({kind:"machine_snapshot",snapshot:{...machine,connection_state:"disconnected",machine_state:"unknown"}});
  expect(frame(lost).nodes.find(n=>n.id==="retry_controller_connection")?.text).toBe("Retry connection");
  const detail=driver.send({kind:"host_root_changed",root:"live",value:{
   pi_recovery:{message:"The saved controller profile is unavailable. Check the selected device and serial cable before retrying."},
  }});
  const before=frame(detail).nodes.find(n=>n.id==="connection_title")!;
  const scroll=driver.send({kind:"input",event:{kind:"scroll",node_id:"connection_recovery",dx:0,dy:80,
   source:"pointer",timestamp:driver.now+1,repeat:false}});
  expect(scroll.some(e=>e.kind==="machine_request")).toBe(false);
  expect(frame(scroll).nodes.find(n=>n.id==="connection_title")!.bounds.y).toBeLessThan(before.bounds.y);
  for(const node_id of ["open_controller_setup","retry_controller_connection"]){
   const move=driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",timestamp:driver.now+1,repeat:false}});
   expect(move.some(e=>e.kind==="machine_request")).toBe(false);
   const node=frame(move).nodes.find(n=>n.id===node_id)!;
   expect(node.interaction.focused).toBe(true);
   expect(node.clip).toEqual(node.bounds);
  }
 } finally {driver.runtime.dispose();}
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

it("only offers local setup to a host that supports it, without requesting a machine action", () => {
 const driver = new Driver({ capabilities: { controller_recovery_local_setup: true } });
 try {
  const opening = driver.load(screen("entry", [], { extensions: required_controller }));
  expect(frame(opening).nodes.some(node => node.id === "open_controller_setup")).toBe(true);
  driver.send({ kind: "input", event: { kind: "focus_next", source: "button", repeat: false, timestamp: driver.now } });
  const setup = driver.send({ kind: "input", event: { kind: "activate", source: "button", repeat: false, timestamp: driver.now } });
  expect(setup.some(effect => effect.kind === "setting_write" && effect.key === "pi_recovery.setup" && effect.value === true)).toBe(true);
  expect(setup.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  const unavailable = driver.send({ kind: "host_root_changed", root: "live", value: { pi_recovery: { message: "Device setup is missing." } } });
  expect(frame(unavailable).nodes.some(node => node.text === "Device setup is missing.")).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
 const unsupported = new Driver();
 try {
  const opening = unsupported.load(screen("entry", [], { extensions: required_controller }));
  expect(frame(opening).nodes.some(node => node.id === "open_controller_setup")).toBe(false);
 } finally {
  unsupported.runtime.dispose();
 }
});

it("keeps the alarm active while offering local setup after a lost connection", () => {
 const driver = new Driver({ capabilities: { controller_recovery_local_setup: true } });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: { ...machine, machine_state: "Alarm", alarms: [{ code: "limit", message: "Limit switch" }] } });
  driver.load(screen("entry", [], { extensions: required_controller }));
  const lost = driver.send({ kind: "machine_snapshot", snapshot: { ...machine, connection_state: "disconnected", machine_state: "unknown" } });
  expect(frame(lost).nodes.some(node => node.id === "~alarm.setup" && node.text === "Device setup")).toBe(true);
  driver.send({ kind: "input", event: { kind: "focus_previous", source: "button", repeat: false, timestamp: driver.now } });
  const setup = driver.send({ kind: "input", event: { kind: "activate", source: "button", repeat: false, timestamp: driver.now } });
  expect(setup.some(effect => effect.kind === "setting_write" && effect.key === "pi_recovery.setup")).toBe(true);
  expect(setup.some(effect => effect.kind === "machine_request")).toBe(false);
  const refreshed = driver.send({ kind: "host_root_changed", root: "live", value: { pi_recovery: { message: "Device setup is missing." } } });
  expect(frame(refreshed).nodes.some(node => node.id === "~alarm.panel")).toBe(true);
  expect(frame(refreshed).nodes.find(node => node.id === "~alarm.reason")?.text).toContain("Device setup is missing.");
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["running","unknown"] as const)("keeps a reported name separate from a selection through link loss with %s playback", state => {
 const driver = new Driver();
 try {
  driver.send({kind:"machine_snapshot",snapshot:{...machine,timestamp:100,
   capabilities:{"job.playback_disputed":state==="unknown"},job:{state,reported_name:"external.nc"}}});
  driver.load(screen("entry",[],{extensions:required_controller}));
  const lost = driver.send({kind:"machine_snapshot",snapshot:{...machine,connection_state:"disconnected"}});
  expect(frame(lost).nodes.find(n=>n.id==="connection_title")?.text).toBe("Connection lost · motion unknown");
  expect(frame(lost).nodes.find(n=>n.id==="connection_job")?.text).toBe("Last reported · external.nc");
  const restored = driver.send({kind:"machine_snapshot",snapshot:{...machine,session_id:2}});
  expect([...lost,...restored].some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(frame(restored).nodes.some(node=>node.text?.includes("external.nc"))).toBe(false);
 } finally { driver.runtime.dispose(); }
});

it("retains the last active file as a warning only while the link is lost", () => {
 const driver = new Driver();
 try {
  driver.send({ kind: "machine_snapshot", snapshot: {
   ...machine, timestamp: 100, machine_state: "Hold:0", job: {state: "running", path: "/sd/part.nc"},
  } });
  driver.load(screen("entry", [], { extensions: required_controller }));
  for (const connection_state of ["disconnected", "connecting", "error"] as const) {
   const effects = driver.send({ kind: "machine_snapshot", snapshot: {
    ...machine, connection_state, machine_state: "unknown", job: {state: "unknown"},
   } });
   const nodes = frame(effects).nodes;
   expect(nodes.some(node => node.text === "Connection lost · motion unknown" && node.clip.height > 0)).toBe(true);
   expect(nodes.some(node => node.text === "Last job · /sd/part.nc")).toBe(true);
   expect(nodes.some(node => node.text === "Send stop")).toBe(false);
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  }
  const reconnected = driver.send({ kind: "machine_snapshot", snapshot: machine });
  expect(reconnected.some(effect => effect.kind === "machine_request")).toBe(false);
  const offline = frame(driver.send({ kind: "machine_snapshot", snapshot: {...machine, connection_state:"disconnected"} }));
  expect(offline.nodes.some(node => node.text?.includes("part.nc"))).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});
