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
 laser: ["Laser readiness", "Enclosure status", "laser-material.yaml"],
 lathe: ["Turning readiness", "Turning setup", "turning.yaml"],
 plotter: ["Drawing readiness", "Media setup", "media.yaml"],
 printer: ["Before Start", "Print monitor", "run-printer.yaml"],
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
  // Every size uses the same keyed row, with no separate action columns.
  expect(names?.bounds.height).toBe(height <= 240 ? 40 : shape === "round" ? 48 : 56);
  expect(names?.clip.width).toBeGreaterThan(100);
  expect(files_frame.nodes.some(node => ["file_more","file_play","file_size","file_start"].includes(node.id))).toBe(false);
  const tap_row = (node_id: string) => driver.send({ kind: "input", event: {
   kind: "select_item", node_id, item_key: path, source: "pointer", timestamp: driver.now + 1, repeat: false,
  } });
  const press_button = (node_id: string) => {
   driver.send({ kind: "input", event: { kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false } });
   return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  };
  const by_button = press_button("controller_files");
  expect(by_button.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(frame(by_button).nodes.find(node=>node.id==="file_detail")?.text).toBe(path);
  press_button("file_dismiss");
  const inspected = tap_row("controller_files");
  expect(inspected.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(inspected).nodes.some(node => node.text === path)).toBe(true);
  expect(frame(inspected).nodes.find(node=>node.id==="file_choose")?.interaction.enabled).toBe(true);
  const form = press_button("file_find");
  expect(form.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(frame(form).nodes.some(node=>node.id==="file_complete")).toBe(true);
  const completed = press_button("file_complete");
  expect(completed.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(frame(completed).nodes.find(node=>node.id==="job_path")?.value).toBe(path);
  press_button("file_find");
  const selection = press_button("file_choose").find(effect => effect.kind === "machine_request");
  if (!selection) throw new Error("Expected one file selection request");
  expect(selection.intent).toEqual({ kind: "job_select", path });
  driver.send({ kind: "machine_completed", key: selection.key, delivery_state: "acknowledged", result: { ok: true, value: null } });
  const selected = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, job: { state: "selected", path } } }));
  expect(selected.nodes.find(node => node.a11y.label === "Review selected job")?.text)
   .toBe("Review");
  expect(selected.nodes.some(node => node.id === "file_start")).toBe(false);
  const returned = activate(selected, "Back to files");
  expect(returned.some(effect => effect.kind === "machine_request")).toBe(false);
  const review = activate(frame(returned), "Review selected job");
  expect(review.some(effect => effect.kind === "machine_request")).toBe(false);
  const requested = review.find(effect => effect.kind === "read_content");
  if (!requested) throw new Error("Expected the Review job content request");
  expect(requested.path).toBe("job-review.yaml");
  const opened = await load(requested);
  let review_frame = frame(opened);
  expect(review_frame.nodes.some(node => node.text === "Review job")).toBe(true);
  const start_button = review_frame.nodes.find(node => node.a11y.label === "Start selected job");
  expect(start_button?.clip.height).toBe(start_button?.bounds.height);
  expect(start_button?.clip.width).toBe(start_button?.bounds.width);
  expect(start_button?.interaction.enabled).toBe(true);
  const review_instance = review_frame.screen_instance_id;
  /** Open a setup route and verify that Back restores the review without dispatching a machine action. */
  const visit_setup = async (action: string, target: string): Promise<RenderFrame> => {
   let focused = review_frame;
   const enclosure_id=family==="laser"?(width===640?"n20":"n18")
    :family==="universal-large"?"n48":width===640?"n34":"n32";
   const shortcut = target==="laser-material.yaml"
    ? focused.nodes.find(node=>node.id===enclosure_id)
    : focused.nodes.find(node => node.a11y.label === action);
   expect(shortcut?.a11y.label).toBe(action);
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
   if (process === "laser") {
    expect(review_frame.nodes.some(node => node.text === "Reported door · closed")).toBe(true);
    expect(review_frame.nodes.some(node => node.text === "Controller readings")).toBe(true);
   }
   if (process !== "printer") {
    const tool = width === 640 ? "n17" : "n15";
    const offset = process === "plotter" ? tool : width === 640 ? "n18" : "n16";
    /** Check the bound pair in its own row even when other readings share the same value. */
    function check_pair(id: string, label: string, value: string): void {
     expect(review_frame.nodes.find(n => n.id === id + ".label")?.text).toBe(label);
     expect(review_frame.nodes.find(n => n.id === id + ".value")?.text).toBe(value);
    }
    const has_tool = process === "cnc" || process === "lathe";
    if (has_tool) check_pair(tool, "Reported tool", "3");
    check_pair(offset, "Work system", "Stale");
    for (const [index, code] of [[0,"No reading"],[1,"G54"],[6,"G59"],[7,"G59.1"],[8,"G59.2"],[9,"G59.3"],[10,"No reading"],[2.5,"No reading"],[54,"No reading"]] as const) {
     const effects = driver.send({ kind: "machine_snapshot", snapshot: {
      ...snapshot, job: { state: "selected", path },
      tool: { value: 0, unit: "index", observed_at: 1000, validity: index === 0 ? "stale" : "known" },
      work_offset: { value: index, unit: "index", observed_at: 1000, validity: "known" },
     } });
     expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
     review_frame = frame(effects);
     check_pair(offset, "Work system", code);
     if (has_tool) check_pair(tool, "Reported tool", index === 0 ? "Stale" : "0");
    }
   } else {
    expect(review_frame.nodes.some(node => node.a11y.label === "Thermal controls")).toBe(false);
    expect(review_frame.nodes.some(node => node.text === "Surface · Material · Heat")).toBe(true);
   }
   review_frame = await visit_setup(action, target);
  } else {
   expect(review_frame.nodes.some(node => Object.values(readiness).some(([heading]) => node.text === heading))).toBe(false);
   const selected_job = { state: "selected", path } as const;
   const profile = {
    status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0, printer: false, cnc: true, laser: true, plotter: false, lathe: false,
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
  // Later telemetry cannot resolve the outcome of the original request.
  for (const job of [
   { state: "selected", path: "/sd/replacement.nc" },
   { state: "running", path },
   { state: "unknown" },
   { state: "idle" },
  ] as const) {
   const update = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, job } });
   expect(update.some(effect => effect.kind === "machine_request")).toBe(false);
   const current = frame(update);
   expect(current.nodes.find(node => node.id === "start_delivery_warning")?.a11y.role).toBe("alert");
   expect(current.nodes.find(node => node.id === "start_delivery_warning.message")?.text).toContain("Start not confirmed");
   expect(current.nodes.find(node => node.id === "review-start")?.interaction.enabled).toBe(false);
   if (job.state === "running") expect(current.nodes.some(node => node.text === "Job already running")).toBe(true);
  }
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

it.each(cases)("%s at %i × %i (%s) can search a partial listing without selection authority", async (family,width,height,shape) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape}});
 const snapshot: MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"job.list":true},
  axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],
  job_listing:{complete:false,entries:[{path:"/sd/part 1.nc",kind:"unknown",selectable:true}]},
 };
 const key = () => ({source:"keyboard" as const,timestamp:driver.now+1,repeat:false});
 const focus = (node_id:string) => driver.send({kind:"input",event:{kind:"focus",node_id,...key()}});
 const activate = (id:string) => {
  focus(id);
  return driver.send({kind:"input",event:{kind:"activate",...key()}});
 };
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const read = driver.send({kind:"start",interface_id:family,entry_screen:"jobs.yaml"}).find(effect=>effect.kind==="read_content");
  if (!read) throw new Error("Missing file browser");
  const effects = await deliver_authored(driver,read);
  expect(frame(effects).nodes.some(node=>node.id==="file_find")).toBe(true);
  const form = frame(activate("file_find"));
  expect(form.nodes.find(node=>node.id==="file_prefix.entry")?.kind).toBe("text_input");
  expect(form.nodes.find(node=>node.id==="file_prefix.icon")?.asset?.path).toBe("shared/icons/search.png");
  focus("file_prefix.entry");
  driver.send({kind:"input",event:{kind:"text",text:"part 170",edit_mode:"replace",...key()}});
  const committed = driver.send({kind:"input",event:{kind:"key",key:"Enter",modifiers:[],pressed:true,...key()}});
  expect(committed.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(activate("file_search").flatMap(effect=>effect.kind==="machine_request"?[effect.intent]:[]))
   .toEqual([{kind:"job_list",path:"/sd/",prefix:"part 170"}]);
  const result = frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,
   job_listing:{prefix:"part 170",complete:true,entries:[{path:"/sd/part 170.nc",kind:"unknown",selectable:true}]}}}));
  expect(result.nodes.find(node=>node.id==="controller_files")?.list_items?.[0]?.key).toBe("/sd/part 170.nc");
 } finally { driver.runtime.dispose(); }
});

it.each([
 ["permission_denied","File listing denied"],
 ["timeout","File listing timed out"],
 ["command_rejected","Cannot read folder"],
] as const)("requests an unknown directory once and distinguishes %s from empty", async (code,message) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY});
 const snapshot: MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"job.list":true},
  axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],job_listing:{entries:[],complete:false},
 };
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const read = driver.send({kind:"start",interface_id:"laser",entry_screen:"jobs.yaml"}).find(effect=>effect.kind==="read_content");
  if (!read) throw new Error("Missing file browser");
  const effects = await deliver_authored(driver,read);
  const requests = effects.filter(effect=>effect.kind==="machine_request");
  expect(requests.map(request=>request.intent)).toEqual([{kind:"job_list",path:"/sd"}]);
  expect(frame(effects).nodes.some(node=>node.text==="Checking folder…")).toBe(true);
  expect(driver.send({kind:"machine_snapshot",snapshot}).some(effect=>effect.kind==="machine_request")).toBe(false);
  const failed = driver.send({kind:"machine_completed",key:requests[0]!.key,delivery_state:"not_sent",
   result:{ok:false,error:{code,message:"Synthetic directory read failure",retryable:false}}});
  expect(frame(failed).nodes.some(node=>node.text===message)).toBe(true);
  expect(frame(failed).nodes.find(node=>node.a11y.label==="Refresh files")?.interaction.enabled).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it.each([
 ["permission_denied","File selection denied"],
 ["malformed_response","Unreadable selection reply"],
 ["timeout","Selection timed out · check controller"],
 ["command_rejected","Controller refused file"],
] as const)("blocks Start after %s even with a late matching file report", async (code,message) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:800,height:480,shape:"rect"}});
 const path = "/sd/late.nc";
 const snapshot: MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"job.select":true,"job.start":true},
  axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],job_listing:{entries:[{path,kind:"unknown",selectable:true}],complete:true},
 };
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const read = driver.send({kind:"start",interface_id:"laser",entry_screen:"jobs.yaml"}).find(effect=>effect.kind==="read_content");
  if (!read) throw new Error("Missing file browser");
  const alias = (await deliver_authored(driver,read)).find(effect=>effect.kind==="read_content");
  if (alias) await deliver_authored(driver,alias);
  /** Tapping a name only inspects it. Selecting is a second action. */
  const review = () => {
   const opened = driver.send({kind:"input",event:{kind:"select_item",node_id:"controller_files",item_key:path,source:"pointer",timestamp:driver.now+1,repeat:false}});
   expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
   driver.send({kind:"input",event:{kind:"focus",node_id:"file_choose",source:"button",timestamp:driver.now+1,repeat:false}});
   return driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
  };
  const pending = review();
  const request = pending.find(effect=>effect.kind==="machine_request");
  if (!request) throw new Error("Missing selection");
  expect(request.intent).toEqual({kind:"job_select",path});
  expect(frame(pending).nodes.find(node=>node.id==="file_choose")?.interaction.enabled).toBe(false);
  const failed = driver.send({kind:"machine_completed",key:request.key,delivery_state:code==="permission_denied"?"not_sent":"outcome_unknown",
   result:{ok:false,error:{code,message:"Synthetic selection failure",retryable:false}}});
  expect(frame(failed).nodes.some(node=>node.text===message)).toBe(true);
  const late = frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,job:{state:"selected",path}}}));
  expect(late.nodes.find(node=>node.id==="file_review")?.interaction.enabled).toBe(false);
  const back = late.nodes.find(node=>node.id==="file_dismiss");
  if (!back) throw new Error("Missing return to files");
  driver.send({kind:"input",event:{kind:"focus",node_id:back.id,source:"button",timestamp:driver.now+1,repeat:false}});
  const returned = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
  expect(returned.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(review().filter(effect=>effect.kind==="machine_request").map(effect=>effect.intent)).toEqual([{kind:"job_select",path}]);
 } finally { driver.runtime.dispose(); }
});

const file_panels = [
 [360,360], [240,240], [640,172], [172,640], [256,144], [320,240],
 [480,320], [600,450], [800,480], [480,800], [1024,600], [1280,720],
] as const;
const navigation_cases = families.flatMap(family => file_panels
 .filter(([w,h]) => supported_size(family,w,h))
 .map(([w,h]) => [family,w,h] as const));

it.each(navigation_cases)("%s %i × %i browses, sorts and reviews by path without running a job", async (family,width,height) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,
  shape:width===height?"round":"rect",orientation:height>width?"portrait":"landscape"}});
 const folder="/sd/Fixtures", first="/sd/Housing-left-finish-rev07.nc", last="/sd/Housing-left-finish-rev08.nc";
 const snapshot:MachineSnapshot = {session_id:9,connection_state:"connected",machine_state:"Idle",timestamp:1000,
  capabilities:{"job.list":true,"job.select":true,"job.start":true},axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],
  job_listing:{complete:true,entries:[
   {path:folder,kind:"directory",selectable:false},
   {path:last,kind:"unknown",selectable:true,bytes:"12000"},
   {path:first,kind:"unknown",selectable:true,bytes:"800"},
  ]}};
 const input = () => ({timestamp:driver.now+1,source:"button" as const,repeat:false});
 const open = (item_key:string) => driver.send({kind:"input",event:{...input(),source:"touch",kind:"select_item",node_id:"controller_files",item_key}});
 const press = (node_id:string) => {
  driver.send({kind:"input",event:{...input(),kind:"focus",node_id}});
  return driver.send({kind:"input",event:{...input(),kind:"activate"}});
 };
 const rows = (effects:readonly CoreEffect[]) => frame(effects).nodes.find(n=>n.id==="controller_files");
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const read=driver.send({kind:"start",interface_id:family,entry_screen:"jobs.yaml"}).find(e=>e.kind==="read_content");
  if(!read)throw Error("Files route missing");
  const initial=await deliver_authored(driver,read);
  const list=rows(initial);
  if (width >= 800 && family !== "universal-small") {
   const has_hint = (effects: readonly CoreEffect[]): boolean =>
    frame(effects).nodes.some(node => node.id === "file_hint");
   expect(has_hint(initial)).toBe(true);
   const empty = driver.send({kind:"machine_snapshot",snapshot:{...snapshot,job_listing:{complete:true,entries:[]}}});
   expect(has_hint(empty)).toBe(false);
   expect(has_hint(driver.send({kind:"machine_snapshot",snapshot}))).toBe(true);
   press("file_sort");
   press("file_sort");
   const recent = press("file_sort");
   expect(has_hint(recent)).toBe(false);
   expect(has_hint(press("file_sort"))).toBe(true);
   expect([...empty, ...recent].some(effect => effect.kind === "machine_request")).toBe(false);
  }
  expect(list?.list_keys).toEqual([folder,last,first]);
  expect(list?.clip.height).toBeGreaterThan(20);
  expect(list?.list_items?.[1]?.text).not.toEqual(list?.list_items?.[2]?.text);
  expect(rows(press("file_sort"))?.list_keys).toEqual([folder,first,last]);
  expect(rows(press("file_sort"))?.list_keys).toEqual([folder,last,first]);
  const inspect=open(last);
  expect(inspect.some(e=>e.kind==="machine_request")).toBe(false);
  expect(frame(inspect).nodes.find(n=>n.id==="file_detail")?.text).toBe(last);
  expect(frame(inspect).nodes.find(n=>n.id==="file_choose")?.clip.height).toBeGreaterThanOrEqual(32);
  expect(frame(inspect).nodes.some(n=>n.id==="file_start")).toBe(false);
  const other = frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,job:{state:"selected",path:first}}}));
  expect(other.nodes.find(n=>n.id==="file_review")?.interaction.enabled).toBe(false);
  driver.send({kind:"machine_snapshot",snapshot});
  press("file_dismiss");
  expect(rows(press("file_sort"))?.list_keys).toEqual([last]);
  expect(rows(press("file_sort"))?.list_keys).toEqual([folder,last,first]);

  // A watching station can inspect a file without acquiring selection authority.
  const watching=driver.send({kind:"machine_snapshot",snapshot:{...snapshot,capabilities:{"job.list":true,"job.select":false}}});
  expect(frame(watching).nodes.some(node=>node.text==="Read only")).toBe(true);
  const inspected=open(last);
  expect(frame(inspected).nodes.find(node=>node.id==="file_detail")?.text).toBe(last);
  expect(frame(inspected).nodes.find(node=>node.id==="file_choose")?.interaction.enabled).toBe(false);
  const dismissed=press("file_dismiss");
  expect([...watching,...inspected,...dismissed].some(effect=>effect.kind==="machine_request")).toBe(false);
  driver.send({kind:"machine_snapshot",snapshot});

  // Capabilities can also be revoked after selection has already left the panel.
  expect(open(last).some(effect=>effect.kind==="machine_request")).toBe(false);
  const denied=press("file_choose").filter(effect=>effect.kind==="machine_request");
  expect(denied.map(effect=>effect.intent)).toEqual([{kind:"job_select",path:last}]);
  const refusal=driver.send({kind:"machine_completed",key:denied[0]!.key,delivery_state:"not_sent",
   result:{ok:false,error:{code:"permission_denied",message:"Synthetic selection refusal",retryable:false}}});
  expect(frame(refusal).nodes.find(node=>node.id==="file_path_line")?.text).toBe("File selection denied");
  expect(press("file_dismiss").some(effect=>effect.kind==="machine_request")).toBe(false);
  const next=open(first);
  expect(next.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(frame(next).nodes.find(node=>node.id==="file_detail")?.text).toBe(first);
  const retried=press("file_choose").filter(effect=>effect.kind==="machine_request");
  expect(retried.map(effect=>effect.intent)).toEqual([{kind:"job_select",path:first}]);
  driver.send({kind:"machine_completed",key:retried[0]!.key,delivery_state:"not_sent",
   result:{ok:false,error:{code:"permission_denied",message:"Synthetic selection refusal",retryable:false}}});
  press("file_dismiss");
  const entered=open(folder);
  expect(entered.flatMap(e=>e.kind==="machine_request"?[e.intent]:[])).toEqual([{kind:"job_list",path:folder}]);
 } finally {driver.runtime.dispose()}
});

for (const family of families) {
 it(family+" returns a confirmed choice to Job and keeps file management in Files",async()=>{
  const driver=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width:800,height:480,shape:"rect"}});
  const path="/sd/Clamp.nc";
  const snapshot:MachineSnapshot={
   session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,job:{state:"unknown"},
   capabilities:{"job.list":true,"job.select":true,"job.move":true,"job.delete":true},
   axes:{},outputs:{},temperatures:{},alarms:[],job_listing:{entries:[{kind:"unknown",selectable:true,path}],complete:true},
  };
  const load=async(effects:readonly CoreEffect[]):Promise<RenderFrame>=>{
   for(let depth=0;depth<4;depth++){
    const request=effects.find(effect=>effect.kind==="read_content");
    if(!request)return frame(effects);
    effects=await deliver_authored(driver,request);
   }
   throw Error("File route cycle");
  };
  const press=(node_id:string):readonly CoreEffect[]=>{
   driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",timestamp:driver.now+1,repeat:false}});
   return driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
  };
  const inspect=():RenderFrame=>frame(driver.send({kind:"input",event:{kind:"select_item",node_id:"controller_files",item_key:path,source:"pointer",timestamp:driver.now+1,repeat:false}}));
  try{
   driver.send({kind:"machine_snapshot",snapshot});
   const caller=await load(driver.send({kind:"start",entry_screen:"job.yaml",interface_id:family}));
   const picker_ids = family === "laser" ? ["choose_file_without_job_report"] : ["n11", "n27"];
   const choose=caller.nodes.find(n=>picker_ids.includes(n.id)&&n.interaction.enabled&&n.kind==="button");
   if (family === "laser") {
    expect(caller.nodes.some(node => node.text === "Job status unavailable")).toBe(true);
    expect(caller.nodes.some(node => node.text === "No job running")).toBe(false);
   }
   if(!choose)throw Error("Missing file picker");
   await load(press(choose.id));
   expect(inspect().nodes.some(n=>n.id==="file_manage")).toBe(false);
   const request=press("file_choose").find(e=>e.kind==="machine_request");
   if(!request)throw Error("Missing selection");
   expect(request.intent).toEqual({kind:"job_select",path});
   driver.send({kind:"machine_completed",key:request.key,delivery_state:"acknowledged",result:{ok:true,value:null}});
   expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
   await load(driver.send({kind:"navigate",target:"jobs.yaml",mode:"push"}));
   expect(inspect().nodes.some(n=>n.id==="file_manage")).toBe(true);
   const actions=await load(press("file_manage"));
   expect(actions.nodes.some(n=>n.id==="edit_move")).toBe(true);
   const review=press("edit_delete");
   expect(review.some(e=>e.kind==="machine_request")).toBe(false);
   expect(press("confirm_delete").find(e=>e.kind==="machine_request")?.intent).toEqual({kind:"job_delete",path});
  }finally{driver.runtime.dispose();}
 });
}

it.each(cases)("%s at %i × %i (%s) scrolls to file 170 without selecting or starting",async (family,width,height,shape)=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape}});
 const entries=Array.from({length:200},(_,i)=>({path:"/sd/part "+(i+1)+".nc",kind:"unknown" as const,selectable:true}));
 const snapshot:MachineSnapshot={
  session_id:9,connection_state:"connected",machine_state:"Idle",timestamp:1000,
  capabilities:{"job.list":true,"job.select":true,"job.start":true},axes:{},outputs:{},temperatures:{},
  job:{state:"idle"},alarms:[],job_listing:{entries,complete:true},
 };
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const read=driver.send({kind:"start",interface_id:family,entry_screen:"jobs.yaml"}).find(e=>e.kind==="read_content");
  if(!read)throw Error("Files route missing");
  const list=(effects:readonly CoreEffect[])=>{
   expect(effects.some(e=>e.kind==="machine_request")).toBe(false);
   const node=frame(effects).nodes.find(n=>n.id==="controller_files");
   if(!node)throw Error("Missing file rows");
   expect(node.list_items).toHaveLength(200);
   return node;
  };
  let rows=list(await deliver_authored(driver,read));
  const row_height=rows.bounds.height/entries.length;
  const target=entries[169]!.path;
  expect(rows.list_items?.[169]?.key).toBe(target);
  for(const distance of [54,55,60]){
   rows=list(driver.send({kind:"input",event:{
    kind:"scroll",node_id:rows.id,dx:0,dy:distance*row_height,source:"pointer",timestamp:driver.now+1,repeat:false,
   }}));
  }
  const top=rows.bounds.y+169*row_height;
  expect(top).toBeGreaterThanOrEqual(rows.clip.y);
  expect(top+row_height).toBeLessThanOrEqual(rows.clip.y+rows.clip.height);
  const review=driver.send({kind:"input",event:{kind:"select_item",node_id:rows.id,item_key:target,
   source:"touch",timestamp:driver.now+1,repeat:false}});
  expect(review.some(e=>e.kind==="machine_request")).toBe(false);
  expect(frame(review).nodes.find(n=>n.id==="file_detail")?.text).toBe(target);
 }finally{driver.runtime.dispose();}
});

it("distinguishes an acknowledged partial folder without usable rows from a complete empty folder",async ()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,
  capabilities:{"job.list":true},axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],
  job_listing:{complete:false,entries:[]}};
 try{
  driver.send({kind:"machine_snapshot",snapshot});
  const read=driver.send({kind:"start",interface_id:"laser",entry_screen:"jobs.yaml"}).find(e=>e.kind==="read_content");
  if(!read)throw Error("Files route missing");
  const initial=await deliver_authored(driver,read);
  const request=initial.find(e=>e.kind==="machine_request");
  if(!request)throw Error("Missing initial folder request");
  const result=driver.send({kind:"machine_completed",key:request.key,delivery_state:"acknowledged",result:{ok:true,value:null}});
  expect(frame(result).nodes.some(n=>n.text==="Partial list · refresh or search")).toBe(true);
  const empty=driver.send({kind:"machine_snapshot",snapshot:{...snapshot,job_listing:{complete:true,entries:[]}}});
  expect(frame(empty).nodes.some(n=>n.text==="No files in this folder")).toBe(true);
 }finally{driver.runtime.dispose();}
});

const review_sizes = families.flatMap(family => [
 [family, 256, 144, "rect", "n9"],
 [family, 300, 200, "rect", "n10"],
 [family, 360, 360, "round", "n8.value"],
 [family, 640, 172, "rect", "n12"],
 [family, 800, 480, "rect", family === "universal-large" ? "n24.value" : "n8.value"],
] as const).filter(([family, width, height]) => supported_size(family, width, height));

it.each(review_sizes)("%s %i × %i %s should keep Start disabled when reviewing an idle controller without a file", async (family, width, height, shape, state_id) => {
 const viewport = { ...config().viewport, width, height, shape };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { "job.select": true, "job.start": true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: "idle" }, alarms: [],
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const start = driver.send({ kind: "start", interface_id: family, entry_screen: "job-review.yaml" });
  expect(start.some(effect => effect.kind === "machine_request")).toBe(false);
  const request = start.find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing job review request");
  const opened = await deliver_authored(driver, request);
  expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
  const idle = frame(opened);
  expect(idle.nodes.filter(node => node.text === "No file selected")).toHaveLength(1);
  expect(idle.nodes.find(node => node.id === "review-start")?.interaction.enabled).toBe(false);
  const reported = idle.nodes.find(node => node.id === state_id);
  expect(reported?.text).toBe("Idle");
  if (width === 256) expect(reported?.clip.height).toBe(reported?.bounds.height);
  const update = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: 1100, job: { state: "running", path: "/sd/active.nc" },
  } });
  expect(update.some(effect => effect.kind === "machine_request")).toBe(false);
  const running = frame(update);
  expect(running.nodes.find(node => node.id === state_id)?.text).toBe("Running");
  expect(running.nodes.find(node => node.id === "review-start")?.interaction.enabled).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

for (const family of ["cnc", "printer", "laser"]) {
 it.each([[480,320], [800,480], [240,320], [256,144], [320,240], [360,360], [640,172], [480,200], [240,240]] as const)(
  family + " should carry only a matching Pi selection into review at %i × %i", async (width, height) => {
   const path = "/sd/part.nc";
   for (const reviewed of [path, "/sd/other.nc", ""]) {
    const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi:true},
     viewport: {...config().viewport, width, height, shape: width === height ? "round" : "rect"}});
    try {
     const snapshot: MachineSnapshot = {
      session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
      capabilities: {"job.start": true}, axes: {}, outputs: {}, temperatures: {},
      job: {state: "selected", path}, alarms: [],
     };
     driver.send({kind:"machine_snapshot", snapshot});
     driver.send({kind:"host_root_changed", root:"live", value:{pi_reviewed_selection: reviewed}});
     const entry = driver.send({kind:"start", interface_id:family, entry_screen:"job.yaml"})
      .find(effect=>effect.kind==="read_content");
     if (!entry) throw Error("Missing job page");
     const job = frame(await deliver_authored(driver, entry));
     const node_id = height <= 159 ? "n35" : "n36";
     expect(job.nodes.find(node=>node.id===node_id)?.interaction.enabled).toBe(true);
     driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",timestamp:driver.now+1,repeat:false}});
     const opened = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
     expect(opened.some(effect=>effect.kind==="machine_request")).toBe(false);
     const review = opened.find(effect=>effect.kind==="read_content");
     if (!review) throw Error("Missing review");
     expect(review.path).toBe("job-review.yaml");
     const loaded = await deliver_authored(driver, review);
     expect(loaded.some(effect=>effect.kind==="machine_request")).toBe(false);
     expect(frame(loaded).nodes.find(node=>node.id==="review-start")?.interaction.enabled).toBe(reviewed===path);
     if (reviewed === path) {
      const updates: Record<string,string>[] = [{}, {pi_reviewed_selection:path}];
      for (const live of updates) {
       const changed = driver.send({kind:"host_root_changed",root:"live",value:live});
       expect(changed.some(effect=>effect.kind==="machine_request")).toBe(false);
       expect(frame(changed).nodes.find(node=>node.id==="review-start")?.interaction.enabled).toBe(false);
      }
     }
    } finally { driver.runtime.dispose(); }
   }
  });
}

it("should carry the verified Pi publication through printer Files and Job without starting", async () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY, capabilities:{target_pi:true},
  viewport:{...config().viewport,width:800,height:480}});
 const snapshot: MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,
  capabilities:{}, axes:{},outputs:{},temperatures:{},job:{state:"unknown"},alarms:[],
 };
 const filename = "review.gcode";
 const path = "/sd/www/sc-stage-" + "0a".repeat(16) + ".gcode";
 const library = {program_library:{available:true,entries:[{key:filename,text:filename,value:{bytes:4}}],
  bytes_by_name:{[filename]:4}},controller_identity:{device_binding:"installation_marker"}};
 /** Resolve navigation effects, including Back to a retained screen. */
 async function render(effects: readonly CoreEffect[]): Promise<RenderFrame> {
  const request = effects.find(effect=>effect.kind==="read_content");
  const delivered = request ? await deliver_authored(driver,request) : effects;
  expect(delivered.some(effect=>effect.kind==="machine_request")).toBe(false);
  return frame(delivered);
 }
 /** Activate the same stable control used by the packaged printer replay. */
 function activate(node_id: string): readonly CoreEffect[] {
  driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",timestamp:driver.now+1,repeat:false}});
  expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
  const effects = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
  expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
  return effects;
 }
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  driver.send({kind:"host_root_changed",root:"live",value:library});
  await render(driver.send({kind:"start",interface_id:"printer",entry_screen:"home.yaml"}));
  await render(activate("n15"));
  await render(activate("local-programs-link"));
  driver.send({kind:"input",event:{kind:"select_item",node_id:"local_programs_entries",item_key:filename,
   source:"touch",timestamp:driver.now+1,repeat:false}});
  expect(activate("local_programs_review")).toContainEqual({kind:"setting_write",key:"program_library.review",value:filename});
  const reviewed = {...library,program_review:{type:"result",filename,program_bytes:4}};
  driver.send({kind:"host_root_changed",root:"live",value:reviewed});
  expect(activate("local_programs_transfer")).toContainEqual({kind:"setting_write",key:"program_library.transfer",value:filename});
  driver.send({kind:"host_root_changed",root:"live",value:{...reviewed,program_transfer:{type:"verified"}}});
  expect(activate("local_programs_select")).toContainEqual({kind:"setting_write",key:"program_library.select",value:filename});
  driver.send({kind:"machine_snapshot",snapshot:{...snapshot,job:{state:"selected",path}}});
  driver.send({kind:"host_root_changed",root:"live",value:{...reviewed,pi_reviewed_selection:path}});
  for (const id of ["local_programs_back","n40","n16"]) await render(activate(id));
  const review = await render(activate("n36"));
  expect(review.nodes.find(node=>node.id==="n7")?.text).toBe(path);
  expect(review.nodes.find(node=>node.id==="review-start")?.interaction.enabled).toBe(false);
 } finally { driver.runtime.dispose(); }
});
