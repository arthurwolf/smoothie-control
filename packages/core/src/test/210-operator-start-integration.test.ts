// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { deliver_authored, supported_size, config, Driver, frame } from "./runtime_helpers";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];

const cases = families.flatMap(family => [
 [family, 800, 480, "rect"],
 [family, 300, 200, "rect"],
 [family, 640, 172, "rect"],
 [family, 360, 360, "round"],
] as const).filter(([family, width, height]) => supported_size(family, width, height));

const readiness = {
 cnc: ["Machining readiness", "Tool selection", "tools.yaml"],
 laser: ["Laser readiness", "Enclosure / material", "laser-material.yaml"],
 lathe: ["Turning readiness", "Turning setup", "turning.yaml"],
 plotter: ["Drawing readiness", "Media setup", "media.yaml"],
 printer: ["Print readiness", "Print monitor", "run-printer.yaml"],
} as const;

it.each(cases)("%s at %i × %i (%s) keeps file selection, review and Start separate and displays an uncertain handoff", async (family, width, height, shape) => {
 const viewport = { ...config().viewport, width, height, shape };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport });
 const path = "/sd/reviewed.nc";
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { "job.select": true, "job.start": true }, axes: {}, outputs: {}, temperatures: {},
  tool: { value: 3, unit: "index", observed_at: 1000, validity: "known" },
  work_offset: { value: 2, unit: "index", observed_at: 1000, validity: "stale" },
  door: "closed",
  job: { state: "idle" }, alarms: [],
  job_listing: { complete: true, entries: [{ path, kind: "unknown", selectable: true }] },
 };
 /** Drive the same focus and activation events used by the panel. */
 const activate = (rendered: RenderFrame, label: string) => {
  const node = rendered.nodes.find(candidate => candidate.a11y.label === label);
  if (!node) throw new Error(`Expected the ${label} action`);
  driver.send({ kind: "input", event: { kind: "focus", node_id: node.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const files = driver.send({ kind: "start", interface_id: family, entry_screen: "jobs.yaml" })
   .find(effect => effect.kind === "read_content");
  if (!files) throw new Error("Expected the Jobs content request");
  const load = async (request: Extract<CoreEffect, { kind: "read_content" }>) => {
   expect(request.interface_id).toBe(family);
   const effects = await deliver_authored(driver, request);
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   return effects;
  };
  expect(files.path).toBe("jobs.yaml");
  let loaded = await load(files);
  const shared = loaded.find(effect => effect.kind === "read_content");
  if (shared) {
   expect(["shared/machine-v1/jobs/file-browser.yaml", "shared/machine-v1/jobs/controller-files.yaml"])
    .toContain(shared.path);
   loaded = await load(shared);
  }
  const files_frame = frame(loaded);
  expect(files_frame.nodes.some(node => node.id === "job-list-actions")).toBe(true);
  const names = files_frame.nodes.find(node => node.id === "controller_files");
  expect(names?.list_items?.[0]).toMatchObject({key: path, text: "reviewed.nc"});
  // More and Play sit on each file row. Round displays outside the small set put them above the list, for the highlighted file.
  const round = shape === "round" && family !== "universal-small";
  const row_height = height <= 200 ? 40 : 56;
  expect(names?.bounds.height).toBe(row_height);
  for (const id of round ? ["file_more_button", "file_play_button"] : ["file_more", "file_play"]) {
   const action = files_frame.nodes.find(node => node.id === id);
   if (!action || !names) throw new Error(`Expected ${id} beside the file list`);
   if (round) expect(action.bounds.y + action.bounds.height).toBeLessThanOrEqual(names.bounds.y);
   else expect(action.bounds.y).toBe(names.bounds.y);
   expect(action.bounds.width).toBeGreaterThanOrEqual(44);
   expect(action.bounds.height).toBe(round ? 40 : row_height);
  }
  const tap_row = (node_id: string) => driver.send({ kind: "input", event: {
   kind: "select_item", node_id, item_key: path, source: "pointer", timestamp: driver.now + 1, repeat: false,
  } });
  const press_button = (node_id: string) => {
   driver.send({ kind: "input", event: { kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false } });
   return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  };
  const inspected = tap_row("controller_files");
  expect(inspected.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(inspected).nodes.some(node => node.text === path)).toBe(true);
  const more = round ? press_button("file_more_button") : tap_row("file_more");
  expect(more.some(effect => effect.kind === "machine_request")).toBe(false);
  const selection = activate(frame(more), "Select file").find(effect => effect.kind === "machine_request");
  if (!selection) throw new Error("Expected one file selection request");
  expect(selection.intent).toEqual({ kind: "job_select", path });
  driver.send({ kind: "machine_completed", key: selection.key, delivery_state: "acknowledged", result: { ok: true, value: null } });
  const selected = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, job: { state: "selected", path } } }));
  expect(selected.nodes.find(node => node.a11y.label === "Review selected job")?.text)
   .toBe("Review");
  const inline = round ? press_button("file_play_button") : tap_row("file_play");
  expect(inline.some(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toBe(false);
  expect(frame(inline).nodes.find(node => node.id === "file_start")?.interaction.enabled).toBe(true);
  const returned = activate(frame(inline), "Back to files");
  expect(returned.some(effect => effect.kind === "machine_request")).toBe(false);
  const review = activate(frame(returned), "Review selected job");
  expect(review.some(effect => effect.kind === "machine_request")).toBe(false);
  const requested = review.find(effect => effect.kind === "read_content");
  if (!requested) throw new Error("Expected the Review job content request");
  expect(requested.path).toBe("job-review.yaml");
  const opened = await load(requested);
  let review_frame = frame(opened);
  const start_button = review_frame.nodes.find(node => node.a11y.label === "Start selected job");
  expect(start_button?.clip.height).toBe(start_button?.bounds.height);
  expect(start_button?.clip.width).toBe(start_button?.bounds.width);
  expect(start_button?.interaction.enabled).toBe(true);
  const review_instance = review_frame.screen_instance_id;
  /** Open a setup route and verify that Back restores the review without dispatching a machine action. */
  const visit_setup = async (action: string, target: string): Promise<RenderFrame> => {
   let focused = review_frame;
   const shortcut = focused.nodes.find(node => node.a11y.label === action);
   if (!shortcut) throw new Error(`Expected the ${action} review shortcut`);
   for (let step = 0; step < review_frame.nodes.length && focused.focus_id !== shortcut.id; step++) {
    const next = driver.send({ kind: "input", event: { kind: "focus_next", source: "button", timestamp: driver.now + 1, repeat: false } });
    expect(next.some(effect => effect.kind === "machine_request")).toBe(false);
    focused = frame(next);
   }
   expect(focused.focus_id).toBe(shortcut.id);
   const setup = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
   expect(setup.some(effect => effect.kind === "machine_request")).toBe(false);
   const navigation = setup.find(effect => effect.kind === "read_content");
   if (!navigation) throw new Error(`Expected the ${action} content request`);
   const relocated_targets: Readonly<Record<string, string>> = {
    "run-printer.yaml": "shared/machine-v1/printing/playback.yaml",
    "tools.yaml": "shared/machine-v1/motion/tools.yaml",
   };
   const acceptable = [target, relocated_targets[target]];
   expect(acceptable).toContain(navigation.path);
   let entered = await load(navigation);
   const relocated = entered.find(effect => effect.kind === "read_content");
   if (relocated) {
    expect(relocated.path).toStartWith("shared/machine-v1/");
    entered = await load(relocated);
   }
   if (target === "run-printer.yaml") {
    expect(frame(entered).nodes.some(node => node.text === "Print monitor")).toBe(true);
   }
   const returned = driver.send({ kind: "input", event: { kind: "back", source: "button", timestamp: driver.now + 1, repeat: false } });
   expect(returned.some(effect => effect.kind === "machine_request")).toBe(false);
   const restored = frame(returned);
   expect(restored.screen_instance_id).toBe(review_instance);
   expect(restored.focus_id).toBe(shortcut.id);
   expect(restored.nodes.some(node => node.text === path)).toBe(true);
   return restored;
  };
  const dedicated = !family.startsWith("universal");
  if (dedicated) {
   const process = family === "cnc" || family === "laser" || family === "lathe" || family === "plotter" ? family : "printer";
   const [heading, action, target] = readiness[process];
   expect(review_frame.nodes.some(node => node.text === heading)).toBe(true);
   if (process === "cnc" || process === "lathe") {
    expect(review_frame.nodes.some(node => node.text === "Reported tool · 3")).toBe(true);
   }
   if (process === "laser") {
    expect(review_frame.nodes.some(node => node.text === "Reported door · closed")).toBe(true);
    expect(review_frame.nodes.some(node => node.text === "Work system · No reading")).toBe(true);
    expect(review_frame.nodes.some(node => node.text === "Controller readings")).toBe(true);
    for (const [index, code] of [[1, "G54"], [6, "G59"], [2.5, "No reading"], [54, "No reading"]] as const) {
     const effects = driver.send({ kind: "machine_snapshot", snapshot: {
      ...snapshot, job: { state: "selected", path },
      work_offset: { value: index, unit: "index", observed_at: 1000, validity: "known" },
     } });
     expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
     review_frame = frame(effects);
     expect(review_frame.nodes.some(node => node.text === `Work system · ${code}`)).toBe(true);
    }
   } else if (process !== "printer") {
    expect(review_frame.nodes.some(node => node.text === "Work system · No reading")).toBe(true);
   } else {
    expect(review_frame.nodes.some(node => node.a11y.label === "Thermal controls")).toBe(false);
    expect(review_frame.nodes.some(node => node.text === "Surface · Material · Heat")).toBe(true);
   }
   review_frame = await visit_setup(action, target);
  } else {
   expect(review_frame.nodes.some(node => Object.values(readiness).some(([heading]) => node.text === heading))).toBe(false);
   const selected_job = { state: "selected", path } as const;
   const profile = {
    status: "ready", source: "fixture", printer: false, cnc: true, laser: true, plotter: false, lathe: false,
    extruder: false, heated_bed: false, spindle: false, probe: false, fan: false,
    hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
    hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
   } as const;
   const hybrid = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, job: selected_job, interface_profile: profile } });
   expect(hybrid.some(effect => effect.kind === "machine_request")).toBe(false);
   review_frame = frame(hybrid);
   const headings = Object.values(readiness).filter(([heading]) => review_frame.nodes.some(node => node.text === heading));
   expect(headings).toEqual([readiness.cnc, readiness.laser]);
   for (const [, action, target] of headings) {
    review_frame = await visit_setup(action, target);
   }
   const changed = driver.send({
    kind: "machine_snapshot",
    snapshot: { ...snapshot, job: selected_job, interface_profile: { ...profile, cnc: false } },
   });
   expect(changed.some(effect => effect.kind === "machine_request")).toBe(false);
   review_frame = frame(changed);
   expect(review_frame.screen_instance_id).toBe(review_instance);
   expect(review_frame.nodes.some(node => node.text === readiness.cnc[0])).toBe(false);
   expect(review_frame.nodes.some(node => node.text === readiness.laser[0])).toBe(true);
  }
  expect(review_frame.nodes.some(node => node.text === path)).toBe(true);
  const input_source = width === 640 ? "encoder" : width === 800 ? "keyboard" : "button";
  for (let step = 0; step < review_frame.nodes.length && review_frame.focus_id !== start_button?.id; step++) {
   const next = driver.send({ kind: "input", event: {
    kind: "focus_next", source: input_source, timestamp: driver.now + 1, repeat: false,
   } });
   expect(next.some(effect => effect.kind === "machine_request")).toBe(false);
   review_frame = frame(next);
  }
  expect(review_frame.focus_id).toBe(start_button?.id);
  const submitted = driver.send({ kind: "input", event: {
   kind: "activate", source: input_source, timestamp: driver.now + 1, repeat: false,
  } });
  const start = submitted.find(effect => effect.kind === "machine_request");
  if (!start) throw new Error("Expected one Start request");
  expect(start.intent).toEqual({ kind: "job_start", path });
  expect(frame(submitted).nodes.some(node => node.text?.includes("Sending Start request"))).toBe(true);
  const uncertain = frame(driver.send({
   kind: "machine_completed", key: start.key, delivery_state: "outcome_unknown",
   result: { ok: false, error: { code: "timeout", message: "Synthetic acknowledgement loss", retryable: false } },
  }));
  expect(uncertain.nodes.some(node => node.text?.includes("Start not confirmed"))).toBe(true);
  expect(uncertain.nodes.find(node => node.a11y.label === "Start selected job")?.interaction.enabled).toBe(false);
  const disconnected = driver.send({
   kind: "machine_snapshot", snapshot: { ...snapshot, connection_state: "disconnected", job: { state: "unknown" } },
  });
  expect(disconnected.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(disconnected).nodes.find(node => node.a11y.label === "Start selected job")?.interaction.enabled).toBe(false);
  const attempted_after_disconnect = activate(frame(disconnected), "Start selected job");
  expect(attempted_after_disconnect.some(effect => effect.kind === "machine_request")).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each([["cnc", true], ["laser", false], ["printer", true], ["lathe", true]] as const)(
 "%s keeps controller file status separate from Pi-local programs (Pi host %s)",
 async (family, target_pi) => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, capabilities: { target_pi } });
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
   capabilities: { "job.list": true, "job.select": true }, axes: {}, outputs: {}, temperatures: {},
   job: { state: "idle" }, alarms: [],
   job_listing: { complete: false, entries: [{ path: "/sd/sample.nc", kind: "unknown", selectable: true }] },
  };
  const load = async (request: Extract<CoreEffect, { kind: "read_content" }>) =>
   await deliver_authored(driver, request);
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const request = driver.send({ kind: "start", interface_id: family, entry_screen: "jobs.yaml" })
    .find(effect => effect.kind === "read_content");
   if (!request) throw new Error("Missing controller file request");
   let loaded = await load(request);
   const shared = loaded.find(effect => effect.kind === "read_content");
   if (shared) {
    expect(shared.interface_id).toBe(family);
    loaded = await load(shared);
   }
   expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
   const partial = frame(loaded);
   expect(partial.nodes.some(node => node.text === "Partial file list.")).toBe(true);
   expect(partial.nodes.some(node => node.id === "local-programs-link")).toBe(target_pi && family !== "lathe");
   const unavailable = frame(driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, capabilities: {}, job_listing: { complete: false, entries: [] },
   } }));
   expect(unavailable.nodes.some(node => node.text?.includes("File commands unavailable"))).toBe(true);
   expect(unavailable.nodes.find(node => node.a11y.label === "Refresh files")?.interaction.enabled).toBe(false);
   const programs = unavailable.nodes.find(node => node.id === "local-programs-link");
   if (programs) {
    driver.send({ kind: "input", event: { kind: "focus", node_id: programs.id, source: "button", timestamp: driver.now + 1, repeat: false } });
    const entered = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
    expect(entered.some(effect => effect.kind === "machine_request")).toBe(false);
    expect(entered.find(effect => effect.kind === "read_content")?.path).toBe("shared/device-v1/responsive/local-programs.yaml");
   }
  } finally {
   driver.runtime.dispose();
  }
 });
