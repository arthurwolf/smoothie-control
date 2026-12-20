import { existsSync } from "node:fs";
import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_authored_screen, load_controller_screen, supported_size } from "./runtime_helpers";

const processes = ["printer", "cnc", "laser", "plotter", "lathe"] as const;
const families = [
 "printer", "cnc", "laser", "plotter", "lathe", "marlin", "smoothie-glcd", "prusa",
 "universal", "universal-large", "universal-small",
] as const;
const displays = [
 { width: 256, height: 144, shape: "rect" },
 { width: 360, height: 360, shape: "round" },
 { width: 640, height: 172, shape: "rect" },
] as const;

const routes = families.flatMap(family => {
 const fixedProcess = processes.find(process => family === process) ?? "printer";
 const available = family.startsWith("universal") ? processes : [fixedProcess];
 return [
  { family, route: "job.yaml", process: fixedProcess },
  ...available.map(process => ({ family, route: `run-${process}.yaml`, process })),
 ];
});

const shared_playback = "shared/machine-v1/printing/playback.yaml";
/** A set keeps an old page name only while something links to it; otherwise open the shared screen. */
const entry_path = (family: string, route: string): string =>
 existsSync(new URL(`../../../../examples/interface-sets/${family}/${route}`, import.meta.url)) ? route : shared_playback;

it.each(routes.flatMap(route => displays.filter(display => supported_size(route.family, display.width, display.height)).map(display => [route.family, route.route, display.width, route.process, display] as const)))(
 "%s %s at %i px requires a current observation before showing completion",
 async (family, route, _width, process, display) => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, ...display } });
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
   capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: { state: "complete", path: "/sd/fixture.gcode" },
   interface_profile: process_profile(process),
  };
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const loaded = await load_controller_screen(driver, family, entry_path(family, route), shared_playback);
   expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
   const complete = frame(loaded);
   expect_visible_feedback(complete, "Program complete");
   expect(complete.nodes.some(node => node.a11y.label === "Choose next file")).toBe(true);
   expect(complete.nodes.some(node => node.text === "Completed file: /sd/fixture.gcode")).toBe(true);
   expect(complete.nodes.some(node => ["Pause", "Resume"].includes(node.a11y.label ?? ""))).toBe(false);
   const interrupted = driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, connection_state: "disconnected", machine_state: "unknown",
   } });
   expect(interrupted.some(effect => effect.kind === "machine_request")).toBe(false);
   expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
   expect(frame(interrupted).nodes.some(node => node.a11y.label === "Choose next file")).toBe(false);

   const stale = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 0 } });
   expect(stale.some(effect => effect.kind === "machine_request")).toBe(false);
   const unconfirmed = frame(stale);
   expect_visible_feedback(unconfirmed, "Completion unconfirmed");
   expect(unconfirmed.nodes.some(node => node.text === "Program complete")).toBe(false);
   expect(unconfirmed.nodes.some(node => node.a11y.label === "Choose next file")).toBe(false);
   expect(unconfirmed.nodes.some(node => node.text?.startsWith("Completed file"))).toBe(false);
   const unidentified = frame(driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, timestamp: 1001, job: { state: "complete" },
   } }));
   expect(unidentified.nodes.some(node => node.text === "Completed file unavailable")).toBe(true);
  } finally {
   driver.runtime.dispose();
  }
 },
);
const cases = routes.flatMap(route => displays.filter(display => supported_size(route.family, display.width, display.height)).flatMap(display =>
 (["Pause", "Resume"] as const).map(action => [route.family, route.route, display.width, action, route.process, display] as const)));

function expect_visible_feedback(rendered: ReturnType<typeof frame>, text: string) {
 const feedback = rendered.nodes.find(node => node.text === text);
 expect(feedback?.bounds.height).toBeGreaterThan(0);
 expect(feedback?.clip.height).toBe(feedback?.bounds.height);
}

/** Match the installed process for conditional monitor routes. */
function process_profile(process: typeof processes[number]): NonNullable<MachineSnapshot["interface_profile"]> {
 return {
  status: "ready", source: "fixture",
  printer: process === "printer", cnc: process === "cnc", laser: process === "laser",
  plotter: process === "plotter", lathe: process === "lathe",
  extruder: false, heated_bed: false, spindle: false, probe: false, fan: false,
  hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
  hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
 };
}

it.each(cases)("%s %s at %i px reports %s delivery", async (family, route, _width, action, process, display) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, ...display } });
 const observed = action === "Pause" ? "running" : "paused";
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: action === "Pause" ? "Run" : "Hold:0", timestamp: 1000,
  capabilities: { "job.pause": true, "job.resume": true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: observed, path: "/sd/fixture.gcode" }, alarms: [],
  interface_profile: process_profile(process),
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const initial = frame(await load_controller_screen(driver, family, entry_path(family, route), shared_playback));
  if (route === "run-printer.yaml" && observed === "running") {
   expect(initial.nodes.some(node => node.text === "Layer")).toBe(true);
   expect(initial.nodes.some(node => node.text === snapshot.job.path)).toBe(true);
  }
  const control = initial.nodes.find(node => node.a11y.label === action && node.interaction.enabled);
  if (!control) throw new Error(`Missing enabled ${action} action`);
  const submit = () => {
   driver.send({ kind: "input", event: { kind: "focus", node_id: control.id, timestamp: driver.now + 1, source: "button", repeat: false } });
   const effects = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
   const requests = effects.filter(effect => effect.kind === "machine_request");
   expect(requests.map(effect => effect.intent.kind)).toEqual([action === "Pause" ? "job_pause" : "job_resume"]);
   return { effects, key: requests[0]!.key };
  };
  const first = submit();
  expect_visible_feedback(frame(first.effects), `${action} · sending`);
  const denied = frame(driver.send({
   kind: "machine_completed", key: first.key, delivery_state: "not_sent",
   result: { ok: false, error: { code: "permission_denied", message: "Synthetic refusal", retryable: false } },
  }));
  expect_visible_feedback(denied, `${action} not sent`);
  const second = submit();
  const uncertain = frame(driver.send({
   kind: "machine_completed", key: second.key, delivery_state: "outcome_unknown",
   result: { ok: false, error: { code: "timeout", message: "Synthetic reply loss", retryable: false } },
  }));
  expect_visible_feedback(uncertain, `${action} not confirmed`);
  const third = submit();
  const accepted = frame(driver.send({
   kind: "machine_completed", key: third.key, delivery_state: "acknowledged", result: { ok: true, value: null },
  }));
  expect_visible_feedback(accepted, `${action} requested · awaiting confirmation`);
  expect(accepted.nodes.some(node => node.text?.toLowerCase() === observed)).toBe(true);
  const offline = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, connection_state: "disconnected", machine_state: "unknown",
  } });
  expect(offline.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  expect(frame(offline).nodes.some(node => node.a11y.label === "Retry connection")).toBe(true);
  {
   const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 0 } });
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   const unavailable = frame(effects);
   const heading = unavailable.nodes.find(node => node.text === "Waiting for job status");
   if (!heading) throw new Error("Missing the unavailable job heading");
   let revealed = unavailable;
   if (heading.clip.height < heading.bounds.height) {
    // At the smallest size the heading can sit at the edge of the job scroller.
    const dy = heading.bounds.y < heading.clip.y ? -heading.bounds.height : heading.bounds.height;
    const scrolled = driver.send({ kind: "input", event: {
     kind: "scroll", node_id: heading.id, dx: 0, dy, timestamp: driver.now + 1, source: "pointer", repeat: false,
    } });
    expect(scrolled.some(effect => effect.kind === "machine_request")).toBe(false);
    revealed = frame(scrolled);
   }
   expect_visible_feedback(revealed, "Waiting for job status");
   expect(unavailable.nodes.some(node => node.kind === "button" &&
    node.a11y.label === "Refresh observations" && node.interaction.enabled)).toBe(true);
   expect(unavailable.nodes.some(node => node.kind === "button" &&
    ["Pause", "Resume"].includes(node.a11y.label ?? "") && node.interaction.enabled)).toBe(false);
  }
  const restored = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 1001 } }));
  expect(restored.nodes.some(node => node.a11y.label === action && node.interaction.enabled)).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["Back", "Return to job"])("keeps refresh pending through recovery and %s until retry is permitted", async (exit) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button" });
 const unknown: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Unknown", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
  job: { state: "unknown" }, interface_profile: process_profile("cnc"),
 };
 const input = (event: { kind: "focus"; node_id: string } | { kind: "activate" }) =>
  driver.send({ kind: "input", event: { ...event, timestamp: driver.now + 1, source: "button", repeat: false } });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: unknown });
  const initial = frame(await load_controller_screen(driver, "cnc", "job.yaml", shared_playback));
  const control = initial.nodes.find(node => node.a11y.label === "Refresh observations");
  if (!control) throw new Error("Missing observation refresh action");
  const submit = () => {
   input({ kind: "focus", node_id: control.id });
   const effects = input({ kind: "activate" });
   const requests = effects.filter(effect => effect.kind === "machine_request");
   expect(requests.map(effect => effect.intent.kind)).toEqual(["refresh_status"]);
   return { effects, key: requests[0]!.key };
  };
  const first = submit();
  expect(input({ kind: "activate" }).some(effect => effect.kind === "machine_request")).toBe(false);
  expect_visible_feedback(frame(first.effects), "Checking job state…");
  const guidance = frame(first.effects).nodes.find(node => node.a11y.label === "Job recovery");
  if (!guidance) throw new Error("Missing recovery guidance");
  input({ kind: "focus", node_id: guidance.id });
  const guide_read = input({ kind: "activate" }).find(effect => effect.kind === "read_content");
  if (!guide_read) throw new Error("Missing recovery guide read");
  const shared_recovery = "shared/machine-v1/jobs/recovery.yaml";
  expect(["job-recovery.yaml", shared_recovery]).toContain(guide_read.path);
  const guide_effects = await load_authored_screen(driver, guide_read, shared_recovery);
  expect(guide_effects.some(effect => effect.kind === "cancel")).toBe(false);
  const guide = frame(guide_effects);
  const refusal = driver.send({
   kind: "machine_completed", key: first.key, delivery_state: "not_sent",
   result: { ok: false, error: { code: "permission_denied", message: "Synthetic refusal", retryable: false } },
  });
  const visible = refusal.some(effect => effect.kind === "render") ? frame(refusal) : guide;
  expect(visible.screen_instance_id).toBe(guide.screen_instance_id);
  expect(visible.nodes.some(node => node.text === "Refresh not sent")).toBe(false);
  const back = visible.nodes.find(node => node.text === exit && node.kind === "button");
  if (!back) throw new Error(`Missing recovery guide action ${exit}`);
  input({ kind: "focus", node_id: back.id });
  const denied = frame(input({ kind: "activate" }));
  expect(denied.screen_instance_id).toBe(initial.screen_instance_id);
  expect(denied.focus_id).toBe(guidance.id);
  expect_visible_feedback(denied, "Refresh not sent");
  const retry = submit();
  expect(retry.key).not.toEqual(first.key);
  const offline = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...unknown, connection_state: "disconnected" } }));
  const acknowledged = driver.send({
   kind: "machine_completed", key: retry.key, delivery_state: "acknowledged", result: { ok: true, value: null },
  });
  const disconnected = acknowledged.some(effect => effect.kind === "render") ? frame(acknowledged) : offline;
  expect(disconnected.nodes.some(node => node.a11y.label === "Retry connection")).toBe(true);
  expect(disconnected.nodes.some(node => node.text === "No job running")).toBe(false);
  const idle = frame(driver.send({ kind: "machine_snapshot", snapshot: {
   ...unknown, timestamp: 1001, machine_state: "Idle", job: { state: "idle" },
  } }));
  expect(idle.nodes.some(node => node.text === "No job running")).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});
