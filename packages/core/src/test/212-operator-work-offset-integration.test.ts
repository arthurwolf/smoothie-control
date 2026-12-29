// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, failure, type CoreEffect, type MachineSnapshot, type RenderFrame, type RenderNode } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, load_authored_screen, request_controller_screen, supported_size } from "./runtime_helpers";

const shared_work_offset = "shared/machine-v1/motion/work-offset.yaml";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
const cases = families.flatMap(family => [[family, 300, 200], [family, 319, 160], [family, 640, 172]] as const)
 .filter(([family, width, height]) => supported_size(family, width, height));

it.each(families.filter(family => !family.startsWith("universal-")))(
 "%s keeps Positions reachable without sending a zero request on wide origin screens", async family => {
  for (const suffix of [1, 2, 3]) for (const [width, height] of [[700, 400], [800, 480]] as const) {
   const reading = {value: 12, unit: "mm", observed_at: 1000, validity: "known"} as const;
   const locked = width === 700;
   const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
    viewport: {...config().viewport, width, height, shape: "rect"}});
   try {
    driver.send({kind: "machine_snapshot", snapshot: {
     session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
     capabilities: {}, axes: locked ? {x: reading, y: reading, z: reading} : {},
     ...(locked ? {work_offset: {...reading, unit: "index", value: 6 + suffix}} : {}),
     outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"},
    }});
    const path = `zero-g59-${suffix}.yaml`;
    const effects = await load_authored_screen(driver, request_controller_screen(driver, family, path), path);
    expect(effects.some(e => e.kind === "machine_request")).toBe(false);
    const nodes = frame(effects).nodes;
    const positions = nodes.find(n => n.text === "Positions")!;
    expect(positions.clip).toEqual(positions.bounds);
    const active = locked ? `G59.${suffix}` : "No reading";
    expect(nodes.some(n => n.text === active && n.clip.width === n.bounds.width)).toBe(true);
    if (locked) {
     const choices = nodes.filter(n => n.kind === "button" && n.text?.startsWith("Zero G59."));
     expect(choices.length).toBeGreaterThan(0);
     for (const choice of choices) {
      expect(choice.clip).toEqual(choice.bounds);
      expect(choice.bounds.y).toBe(choices[0]!.bounds.y);
      expect(choice.bounds.height).toBeGreaterThanOrEqual(64);
      expect(choice.interaction.enabled).toBe(false);
     }
    }
    const x = positions.bounds.x + positions.bounds.width / 2;
    const y = positions.bounds.y + positions.bounds.height / 2;
    const events = (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
     kind: "input", event: {kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false},
    }));
    expect(events.some(e => e.kind === "machine_request")).toBe(false);
    expect(events.find(e => e.kind === "read_content")?.path).toBe(`coordinate-g59-${suffix}.yaml`);
   } finally { driver.runtime.dispose(); }
  }
 });

it.each(["button", "encoder"] as const)("reveals Positions on the 320 px round lathe using %s", async source => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: {...config().viewport, width: 320, height: 320, shape: "round"}});
 try {
  const reading = {value: 12, unit: "mm", observed_at: 1000, validity: "known"} as const;
  driver.send({kind: "machine_snapshot", snapshot: {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
   capabilities: {}, axes: {x: reading, y: reading, z: reading}, outputs: {}, temperatures: {},
   alarms: [], job: {state: "idle"}, work_offset: {...reading, unit: "index", value: 1},
  }});
  const path = "zero-work-origin.yaml";
  const view = frame(await load_authored_screen(driver, request_controller_screen(driver, "lathe", path), path));
  const positions = view.nodes.find(node => node.text === "Positions")!;
  let current = view;
  for (let i = 0; i < view.nodes.length && current.focus_id !== positions.id; i++) {
   const effects = driver.send({kind: "input", event: {
    kind: "focus_next", source, timestamp: driver.now + 1, repeat: false,
   }});
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   current = frame(effects);
  }
  expect(current.focus_id).toBe(positions.id);
  const revealed = current.nodes.find(node => node.id === positions.id)!;
  expect(revealed.clip).toEqual(revealed.bounds);
  const effects = driver.send({kind: "input", event: {
   kind: "activate", source, timestamp: driver.now + 1, repeat: false,
  }});
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(effects.find(effect => effect.kind === "read_content")?.path).toBe("coordinate-system.yaml");
 } finally { driver.runtime.dispose(); }
});

/** Match the six coordinate-system controls without depending on generated node IDs. */
function choices(rendered: RenderFrame) {
 return rendered.nodes.filter(node => /^G5(?:[4-8]|9(?:\.[123])?)(?:, current)?$/u.test(node.a11y.label ?? ""));
}

it.each([
 [800, 480, "rect", "keyboard"],
 [360, 360, "round", "button"],
 [172, 640, "rect", "encoder"],
] as const)("at %i × %i (%s), %s focus exposes configured zero actions from Prepare", async (width, height, shape, input_source) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: { ...config().viewport, width, height, shape, orientation: width < height ? "portrait" : "landscape" } });
 const observation = { value: 12, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { work_offset: true }, configured_axes: { Z: "lift" },
  axes: { lift: observation }, work_axes: { lift: observation },
  outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
  work_offset: { value: 1, unit: "index", observed_at: 1000, validity: "known" },
 };
 /** Resolve content through the same requests used by the panel. */
 const load = async (effects: readonly CoreEffect[], path: string): Promise<RenderFrame> => {
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const request = effects.find(effect => effect.kind === "read_content");
  if (!request) throw new Error(`Missing content request for ${path}`);
  const allowed_paths = path === "work-offset.yaml" ? [path, shared_work_offset] : [path];
  expect(allowed_paths).toContain(request.path);
  return frame(await load_authored_screen(driver, request, shared_work_offset));
 };
 /** Focus and activate the visible authored control through panel input. */
 const activate = (rendered: RenderFrame, label: string): readonly CoreEffect[] => {
  const button = rendered.nodes.find(node => node.a11y.label === label);
  if (!button) throw new Error(`Missing ${label} action`);
  expect(button.interaction.enabled).toBe(true);
  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: button.id, source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe(button.id);
  return driver.send({ kind: "input", event: {
   kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false,
  } });
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const prepare = await load(driver.send({
   kind: "start", interface_id: "printer", entry_screen: "prepare.yaml",
  }), "prepare.yaml");
  const work_origin = await load(activate(prepare, "Work origin"), "work-offset.yaml");
  let confirmation = await load(activate(work_origin, "Set G54 origin…"), "zero-confirm.yaml");
  expect(confirmation.nodes.some(node =>
   node.a11y.label === "Zero G54 X and Z" && node.interaction.enabled)).toBe(false);
  confirmation = frame(driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, configured_axes: { X: "gantry", Y: "cross", Z: "lift" },
   axes: { gantry: observation, cross: observation, lift: observation },
  } }));
  const exposed = new Set<string>();
  for (let step = 0; step < confirmation.nodes.length && exposed.size < 3; step++) {
   const next = driver.send({ kind: "input", event: {
    kind: "focus_next", source: input_source, timestamp: driver.now + 1, repeat: false,
   } });
   expect(next.some(effect => effect.kind === "machine_request")).toBe(false);
   confirmation = frame(next);
   const focused = confirmation.nodes.find(node => node.id === confirmation.focus_id);
   const label = focused?.a11y.label;
   if (!focused || !label?.startsWith("Zero G54")) continue;
   expect(focused.bounds.y).toBeGreaterThanOrEqual(focused.clip.y - 0.02);
   expect(focused.bounds.y + focused.bounds.height).toBeLessThanOrEqual(focused.clip.y + focused.clip.height + 0.02);
   exposed.add(label);
  }
  expect([...exposed].sort()).toEqual(["Zero G54 X and Y", "Zero G54 Z"]);
  // X and Z together belong to a machine without Y, such as a lathe.
  expect(confirmation.nodes.some(node => node.a11y.label === "Zero G54 X and Z")).toBe(false);
  const activation = activate(confirmation, "Zero G54 Z");
  expect(activation.flatMap(effect =>
   effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_work_offset", index: 1, zero_axes: ["lift"] }]);
  const request = activation.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Missing zero-origin request");
  expect(frame(activation).nodes.some(node => node.text === "Request pending.")).toBe(true);
  const denied = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "not_sent",
   result: failure("fixture_denied", "Simulated host denied the zero-origin request"),
  }));
  expect(denied.nodes.some(node => node.text === "Request not sent")).toBe(true);
  expect(denied.nodes.find(node => node.a11y.label === "Zero G54 Z")?.interaction.enabled).toBe(true);
  const disconnected = frame(driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, session_id: 2, connection_state: "disconnected", machine_state: "unknown",
  } }));
  expect(disconnected.nodes.some(node =>
   node.a11y.label === "Zero G54 Z" && node.interaction.enabled)).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each([["lathe", true], ["lathe", false], ["universal-small", true]] as const)("%s with a declared lathe %p offers X and Z together", async (family, declared) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 320, height: 240 } });
 const observation = { value: 12, unit: "mm", observed_at: 1000, validity: "known" } as const;
 try {
  driver.send({ kind: "machine_snapshot", snapshot: {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
   capabilities: { work_offset: true }, configured_axes: { X: "radial", Z: "carriage" },
   ...(declared ? { interface_profile: {
    status: "ready", source: "fixture", lathe: true, cnc: false, laser: false, printer: false, plotter: false,
    extruder: false, heated_bed: false, spindle: false, fan: false, probe: false, tool_count: 0, unmapped_count: 0,
    hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
    hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: ""
   } } : {}),
   axes: { radial: observation, carriage: observation }, work_axes: { radial: observation, carriage: observation },
   outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
   work_offset: { value: 1, unit: "index", observed_at: 1000, validity: "known" },
  } });
  const content_request = request_controller_screen(driver, family, "zero-confirm.yaml");
  const confirmation = frame(await load_authored_screen(driver, content_request, shared_work_offset));
  const pair = confirmation.nodes.find(node => node.a11y.label === "Zero G54 X and Z");
  if (!pair) throw new Error("Missing the X and Z origin action");
  expect(pair.interaction.enabled).toBe(true);
  expect(confirmation.nodes.find(node => node.a11y.label === "Zero G54 X and Y")?.interaction.enabled ?? false).toBe(false);
  driver.send({ kind: "input", event: { kind: "focus", node_id: pair.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const activation = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(activation.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_work_offset", index: 1, zero_axes: ["radial", "carriage"] }]);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(cases)("%s at %i × %i shows the active frame and gates coordinate system changes", async (family, width, height) => {
 const viewport = { ...config().viewport, width, height };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { work_offset: true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: "idle" }, alarms: [],
  work_offset: { value: 1, unit: "index", observed_at: 1000, validity: "known" },
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const content_request = request_controller_screen(driver, family, "work-offset.yaml");
  const loaded = await load_authored_screen(driver, content_request, shared_work_offset);
  expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
  const rendered = frame(loaded);
  expect(rendered.nodes.some(node => node.text === "Active system: G54")).toBe(true);
  const controls = choices(rendered);
  expect(controls.map(node => node.a11y.label?.replace(", current", ""))).toEqual(["G54", "G55", "G56", "G57", "G58", "G59", "G59.1", "G59.2", "G59.3"]);
  expect([2, 3]).toContain(new Set(controls.map(node => node.bounds.y)).size);
  expect(Math.min(...controls.map(node => node.bounds.width))).toBeGreaterThanOrEqual(40);
  const fully_visible = (node: RenderNode | undefined) => !!node && node.bounds.height > 0 && node.clip.height === node.bounds.height;
  expect(controls.every(fully_visible)).toBe(true);
  expect(controls[0]?.a11y.label).toBe("G54, current");
  const next = controls[5];
  if (!next) throw new Error("Expected the G59 action");
  expect(next.interaction.enabled).toBe(true);
  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: next.id, source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe(next.id);
  expect(fully_visible(focused.nodes.find(node => node.id === next.id))).toBe(true);
  const activation = driver.send({ kind: "input", event: {
   kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false,
  } });
  expect(activation.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_work_offset", index: 6 }]);
  const request = activation.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Missing coordinate-system request");
  const pending = frame(activation);
  expect(pending.nodes.some(node => node.text === "Request pending.")).toBe(true);
  expect(choices(pending).filter(node => !node.a11y.label?.endsWith(", current")).every(node => !node.interaction.enabled)).toBe(true);
  const acknowledged = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "acknowledged",
   result: { ok: true, value: null },
  }));
  expect(acknowledged.nodes.some(node => node.text === "Request accepted")).toBe(true);
  expect(acknowledged.nodes.some(node => node.text === "Active system: G54")).toBe(true);
  // Stale data keeps the authored screen visible. Losing the connection replaces it.
  const stale_effects = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: 1003, machine_state: "unknown",
   work_offset: { value: 1, unit: "index", observed_at: 1000, validity: "stale" },
  } });
  expect(stale_effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const stale = frame(stale_effects);
  expect(stale.nodes.some(node => node.text === "Active system: Unavailable")).toBe(true);
  const stale_controls = choices(stale);
  expect(stale_controls).toHaveLength(9);
  expect(stale_controls.every(node => !node.interaction.enabled)).toBe(true);
  const offline = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, session_id: 2, connection_state: "disconnected", machine_state: "unknown",
  } });
  expect(offline.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  const disconnected = frame(offline);
  expect(disconnected.nodes.some(node => node.a11y.label === "Retry connection")).toBe(true);
  expect(choices(disconnected)).toHaveLength(0);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(families.flatMap(family => [7, 8, 9].map(index => [family, index] as const)))(
 "%s displays positions only for the active extended work system at index %i", async (family, index) => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: { ...config().viewport, width: 800, height: 480 } });
  const position = { value: 17, unit: "mm", observed_at: 1000, validity: "known" } as const;
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
   capabilities: { work_offset: true }, axes: { x: position }, work_axes: { x: position },
   outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
   work_offset: { ...position, unit: "index", value: index },
  };
  const path = `coordinate-g59-${index - 6}.yaml`;
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const loaded = await load_authored_screen(driver, request_controller_screen(driver, family, path), path);
   expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
   const active = frame(loaded).nodes.map(node => node.text);
   expect(active).toContain("Active system");
   expect(frame(loaded).nodes.find(node => node.id === "active_system.value_mono")?.text).toBe(`G59.${index - 6}`);
   expect(active).toContain("17 mm");
   expect(active).not.toContain("Not the active system");
   expect(active).not.toContain("Work system change not permitted");
   const locked = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, capabilities: {} } });
   expect(locked.some(effect => effect.kind === "machine_request")).toBe(false);
   expect(frame(locked).nodes.map(node => node.text)).toContain("Work system change not permitted");
  for (const [value, validity, activeValue, message] of [
   [1, "known", "G54", "Not the active system"], [index, "stale", "Stale", "Active system unknown"],
   [1.5, "known", "No reading", "Active system unknown"], [10, "known", "No reading", "Active system unknown"],
   ] as const) {
    const effects = driver.send({ kind: "machine_snapshot", snapshot: {
     ...snapshot, work_offset: { ...position, unit: "index", value, validity },
    } });
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    const texts = frame(effects).nodes.map(node => node.text);
    expect(texts).toContain("Active system");
    expect(frame(effects).nodes.find(node => node.id === "active_system.value_mono")?.text).toBe(activeValue);
    expect(texts).not.toContain("17 mm");
    expect(texts).not.toContain("Work system change not permitted");
    expect(texts).toContain(message);
   }
  } finally {
   driver.runtime.dispose();
  }
 });

it.each([1,2,3,4,5,6,7,8,9])("limits laser focus review to Z in work system %i on the 360 circle",async index=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:360,height:360,shape:"round"}});
 const reading={value:1,unit:"mm",observed_at:1,validity:"known" as const};
 const snapshot:MachineSnapshot={
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1,
  capabilities:{work_offset:true,jog:true},configured_axes:{X:"left",Y:"back",Z:"lift"},
  axes:{left:reading,back:reading,lift:reading},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],
  work_offset:{...reading,unit:"index",value:index},
 };
 const activate=(node_id:string)=>{
  const focus=driver.send({kind:"input",event:{kind:"focus",node_id,timestamp:driver.now+1,source:"button",repeat:false}});
  expect(focus.some(e=>e.kind==="machine_request")).toBe(false);
  return driver.send({kind:"input",event:{kind:"activate",timestamp:driver.now+1,source:"button",repeat:false}});
 };
 const navigate=async (id:string)=>{
  const events=activate(id);
  expect(events.some(e=>e.kind==="machine_request")).toBe(false);
  const read=events.find(e=>e.kind==="read_content");
  if(!read)throw Error("Missing route from "+id);
  const loaded=await deliver_authored(driver,read);
  expect(loaded.some(e=>e.kind==="machine_request")).toBe(false);
  return {read,view:frame(loaded)};
 };
 try{
  driver.send({kind:"machine_snapshot",snapshot});
  const prepare=frame(await deliver_authored(driver,request_controller_screen(driver,"laser","laser-preflight.yaml")));
  expect(prepare.nodes.find(n=>n.id==="n6")?.text).toBe("Enclosure status");
  const enclosure=await navigate("n6");
  expect(enclosure.read.path).toBe("laser-material.yaml");
  expect(enclosure.view.nodes.find(n=>n.id==="n8")?.text).toBe("No reading");
  for(const door of ["open","closed"] as const){
   const view=frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,door}}));
   expect(view.nodes.find(n=>n.id==="n8")?.text).toBe(door==="open"?"Open":"Closed");
  }
  const back=driver.send({kind:"input",event:{kind:"back",timestamp:driver.now+1,source:"button",repeat:false}});
  expect(frame(back).screen_instance_id).toBe(prepare.screen_instance_id);
  const focus=await navigate("n7");
  expect(focus.read.path).toBe("laser-focus.yaml");
  const availability=focus.view.nodes.find(n=>n.id==="n6");
  expect(availability?.text).toContain("autofocus");
  expect(availability?.clip).toEqual(availability?.bounds);
  const review=await navigate("n"+(7+index));
  expect(review.read.screen_arguments).toMatchObject({scope:"z"});
  const action=index===1?"n10":index<=6?"n"+(16+index):"n11";
  const controls=review.view.nodes.filter(n=>n.kind==="button"&&n.asset?.path==="shared/icons/focus-centered.png");
  expect(controls.map(n=>n.id)).toEqual([action]);
  const changed=frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,work_offset:{...reading,unit:"index",value:index===1?2:1}}}));
  expect(changed.nodes.find(n=>n.id===action)?.interaction.enabled).toBe(false);
  const restored=frame(driver.send({kind:"machine_snapshot",snapshot}));
  expect(restored.nodes.find(n=>n.id===action)?.interaction.enabled).toBe(false);
  expect(restored.nodes.some(n=>n.text==="Reopen origin review")).toBe(true);
  const returned=driver.send({kind:"input",event:{kind:"back",timestamp:driver.now+1,source:"button",repeat:false}});
  expect(frame(returned).screen_instance_id).toBe(focus.view.screen_instance_id);
  const reopened=await navigate("n"+(7+index));
  expect(reopened.view.nodes.find(n=>n.id===action)?.interaction.enabled).toBe(true);
  const request=activate(action);
  expect(request.flatMap(e=>e.kind==="machine_request"?[e.intent]:[])).toEqual([{kind:"set_work_offset",index,zero_axes:["lift"]}]);
 }finally{driver.runtime.dispose();}
});

it.each(families)("%s inspects the second fixture without writing or showing first-fixture coordinates", async family => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",
  viewport:{...config().viewport,width:800,height:480,shape:"rect"}});
 const reading = {value:17,unit:"mm",observed_at:1000,validity:"known"} as const;
 const snapshot:MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,
  capabilities:{work_offset:true},axes:{x:reading},work_axes:{x:reading},
  work_offset:{...reading,unit:"index",value:1},job:{state:"idle"},outputs:{},temperatures:{},alarms:[],
 };
 const inspect = family==="universal-large" ? "n23" : "n7";
 const select = family==="universal-large" ? "n26" : "n10";
 /** Drive the authored control by stable identity, keeping focus free of side effects. */
 function press(node_id:string):readonly CoreEffect[]{
  const focus=driver.send({kind:"input",event:{kind:"focus",node_id,timestamp:driver.now+1,source:"button",repeat:false}});
  expect(focus.some(e=>e.kind==="machine_request")).toBe(false);
  expect(frame(focus).focus_id).toBe(node_id);
  return driver.send({kind:"input",event:{kind:"activate",timestamp:driver.now+1,source:"button",repeat:false}});
 }
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const grid=frame(await deliver_authored(driver,request_controller_screen(driver,family,"coordinate-systems.yaml")));
  expect(grid.nodes.find(n=>n.id===inspect)?.text).toBe("G55");
  const navigation=press(inspect);
  expect(navigation.some(e=>e.kind==="machine_request")).toBe(false);
  const read=navigation.find(e=>e.kind==="read_content");
  if(!read)throw Error("Missing inspection route for "+family);
  expect(read.screen_arguments).toMatchObject({system:"G55"});
  const loaded=await deliver_authored(driver,read);
  expect(loaded.some(e=>e.kind==="machine_request")).toBe(false);
  const preview=frame(loaded);
  expect(preview.nodes.some(n=>n.text==="Not the active system")).toBe(true);
  expect(preview.nodes.some(n=>n.text==="17 mm")).toBe(false);
  const activation=press(select);
  const commands=activation.filter(e=>e.kind==="machine_request");
  expect(commands.map(e=>e.intent)).toEqual([{kind:"set_work_offset",index:2}]);
  const ack=frame(driver.send({kind:"machine_completed",key:commands[0]!.key,delivery_state:"acknowledged",result:{ok:true,value:null}}));
  expect(ack.nodes.some(n=>n.text==="17 mm")).toBe(false);
  const active=frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:1001,
   work_offset:{...reading,unit:"index",value:2,observed_at:1001},work_axes:{x:{...reading,value:23,observed_at:1001}}}}));
  expect(active.nodes.some(n=>n.text==="23 mm")).toBe(true);
  expect(active.nodes.find(n=>n.id===select)?.interaction.enabled??false).toBe(false);
  const back=driver.send({kind:"input",event:{kind:"back",timestamp:driver.now+1,source:"button",repeat:false}});
  expect(back.some(e=>e.kind==="machine_request")).toBe(false);
  expect(frame(back).screen_instance_id).toBe(grid.screen_instance_id);
  expect(frame(back).nodes.find(n=>n.id===inspect)?.text).toBe("G55 · active");
 } finally {driver.runtime.dispose();}
});

const inspection_sizes = families.flatMap(family => {
 const sizes = family === "universal-large" ? [[1024,600]] : [[320,240],[360,360],[640,172]];
 return sizes.map(([width, height]) => [family, width!, height!] as const);
});

it.each(inspection_sizes)("%s exposes all nine work systems at %i × %i and returns from G59.3 without a command", async (family, width, height) => {
 const driver = new Driver({
  registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: {...config().viewport, width, height, shape: width === height ? "round" : "rect"},
 });
 const first = family === "universal-large" ? 22 : 6;
 const last = "n" + (first + 8);
 /** Inspection must never select a work system on the controller. */
 function inspect(effects: readonly CoreEffect[]): readonly CoreEffect[] {
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  return effects;
 }
 try {
  driver.send({kind:"machine_snapshot", snapshot:{
   session_id:1, connection_state:"connected", machine_state:"Idle", timestamp:1000,
   capabilities:{work_offset:true}, axes:{}, job:{state:"idle"}, outputs:{}, temperatures:{}, alarms:[],
   work_offset:{value:9, unit:"index", observed_at:1000, validity:"known"},
  }});
  const grid = frame(inspect(await deliver_authored(driver, request_controller_screen(driver, family, "coordinate-systems.yaml"))));
  for (const index of Array.from({length:9}, (_, offset) => first + offset)) {
   const node = grid.nodes.find(item => item.id === "n" + index);
   expect(node?.kind).toBe("button");
   expect(node?.clip.height).toBeGreaterThan(0);
   expect(node?.clip).toEqual(node?.bounds);
  }
  const action = grid.nodes.find(node => node.id === last);
  if (!action) throw Error("Missing G59.3");
  expect(action.text).toBe("G59.3 · active");
  const point = {x:action.clip.x + action.clip.width / 2, y:action.clip.y + action.clip.height / 2};
  const effects = (["pointer_down","pointer_up"] as const).flatMap(kind => inspect(driver.send({
   kind:"input", event:{kind, ...point, id:1, source:"touch", repeat:false, timestamp:driver.now+1},
  })));
  const read = effects.find(effect => effect.kind === "read_content");
  if (!read) throw Error("Missing G59.3 inspection");
  expect(read.path).toContain("coordinate-g59-3.yaml");
  const inspected = await deliver_authored(driver, read);
  inspect(inspected);
  const inspectedTexts = frame(inspected).nodes.map(node => node.text);
  expect(inspectedTexts).toContain("Active system");
  expect(frame(inspected).nodes.find(node => node.id === "active_system.value_mono")?.text).toBe("G59.3");
  const back = frame(inspect(driver.send({kind:"input", event:{kind:"back", source:"button", repeat:false, timestamp:driver.now+1}})));
  expect(back.screen_instance_id).toBe(grid.screen_instance_id);
 } finally {
  driver.runtime.dispose();
 }
});

const extended_layouts = [[320,240],[480,200],[800,480],[360,360],[240,240],[320,120],[640,172]] as const;
for (const family of families) for (const suffix of [1,2,3]) for (const page of ["coordinate","zero"]) {
 const path = `${page}-g59-${suffix}.yaml`;
 const layouts = family === "universal-large" ? [[600,400],[800,480]] as const
  : extended_layouts.filter(([width,height]) => family !== "universal-small" || width < 600 || height < 400);
 for (const input of ["touch", "button"]) it.each(layouts)(`${family} ${path} ${input} tracks delivery independently of readings at %i × %i`, async (width,height) => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls:"two_button",
   viewport:{...config().viewport,width,height,shape:width===360?"round":"rect"}});
  const reading = {value:1,unit:"mm",observed_at:1,validity:"known" as const};
  const index = suffix + 6;
  const snapshot:MachineSnapshot = {
   session_id:1, connection_state:"connected", machine_state:"Idle", timestamp:1,
   capabilities:{work_offset:true}, configured_axes:{X:"left",Y:"back",Z:"lift"},
   axes:{left:reading,back:reading,lift:reading},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],
   work_offset:{...reading,unit:"index",value:page==="zero"?index:1},
  };
  try {
   driver.send({kind:"machine_snapshot",snapshot});
   const initial = frame(await load_authored_screen(driver,request_controller_screen(driver,family,path),path));
   expect(initial.nodes.some(n => n.id==="work_offset_result")).toBe(false);
   if (page==="coordinate") {
    expect(initial.nodes.find(n=>n.id==="active_system.label")?.text).toBe("Active system");
    expect(initial.nodes.find(n=>n.id==="active_system.value_mono")?.text).toBe("G54");
   }
   const sidebar = family === "universal-large" && width >= 700;
   const node_id = page==="zero" ? (sidebar?"n27":height<159?"n10":"n11") : (sidebar?"n24":height<159?"n7":"n8");
   const focused = frame(driver.send({kind:"input",event:{kind:"focus",node_id,timestamp:driver.now+1,source:"button",repeat:false}}));
   expect(focused.focus_id).toBe(node_id);
   const control = focused.nodes.find(node=>node.id===node_id)!;
   expect(control.clip.width).toBeGreaterThan(0);
   expect(control.clip.height).toBeGreaterThan(0);
   const point = {x:control.clip.x + control.clip.width / 2, y:control.clip.y + control.clip.height / 2};
   if (input==="touch") {
    const down = driver.send({kind:"input",event:{kind:"pointer_down",...point,id:1,source:"touch",repeat:false,timestamp:driver.now+1}});
    expect(down.some(effect=>effect.kind==="machine_request")).toBe(false);
   }
   const activation = input==="touch"
    ? driver.send({kind:"input",event:{kind:"pointer_up",...point,id:1,source:"touch",repeat:false,timestamp:driver.now+1}})
    : driver.send({kind:"input",event:{kind:"activate",timestamp:driver.now+1,source:"button",repeat:false}});
   const requests = activation.filter(e=>e.kind==="machine_request");
   expect(requests.map(e=>e.intent)).toEqual([page==="zero"?{kind:"set_work_offset",index,zero_axes:["lift"]}:{kind:"set_work_offset",index}]);
   const pending = frame(activation);
   expect(pending.nodes.find(n=>n.id==="work_offset_result")?.text).toBe("Sending work offset…");
   expect(pending.nodes.find(n=>n.id===node_id)?.interaction.enabled).toBe(false);
   const acknowledged = suffix===1;
   const complete = frame(driver.send({kind:"machine_completed",key:requests[0]!.key,
    delivery_state:acknowledged?"acknowledged":suffix===2?"not_sent":"outcome_unknown",
    result:acknowledged?{ok:true,value:null}:failure("fixture_error","Simulated response")}));
   for (const view of [pending,complete]) {
    const feedback = view.nodes.find(n=>n.id==="work_offset_result");
    expect(feedback?.clip).toEqual(feedback?.bounds);
    expect(feedback?.bounds.height).toBeGreaterThan(0);
   }
   expect(complete.nodes.find(n=>n.id==="work_offset_result")?.text).toBe(
    acknowledged?"Last offset request accepted":suffix===2?"Last offset request not sent":"Last offset unconfirmed");
  } finally { driver.runtime.dispose(); }
 });
}

const g59_display_cases = [1,2,3].flatMap(suffix => extended_layouts.map(([width,height])=>[suffix,width,height] as const));
it.each(g59_display_cases)("CNC G59.%i reports only validated active-system values at %i × %i",async(suffix,width,height)=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",
  viewport:{...config().viewport,width,height,shape:width===360?"round":"rect"}});
 const reading={value:1,unit:"index",observed_at:1000,validity:"known" as const};
 const base:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,
  capabilities:{work_offset:true},axes:{},work_axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],work_offset:reading};
 try {
  driver.send({kind:"machine_snapshot",snapshot:base});
  const path=`coordinate-g59-${suffix}.yaml`;
  const initial=frame(await load_authored_screen(driver,request_controller_screen(driver,"cnc",path),path));
  for(const [value,validity,expected] of [
   [suffix+6,"known",`G59.${suffix}`],[1,"known","G54"],[suffix+6,"stale","Stale"],
   [1.5,"known","No reading"],[10,"known","No reading"],
  ] as const){
   const effects=driver.send({kind:"machine_snapshot",snapshot:{...base,work_offset:{...reading,value,validity}}});
   expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
   const view=frame(effects);
   const label=view.nodes.find(node=>node.id==="active_system.label");
   const active=view.nodes.find(node=>node.id==="active_system.value_mono");
   expect(label?.text).toBe("Active system");
   expect(active?.text).toBe(expected);
   expect(label?.clip).toEqual(label?.bounds);
   expect(active?.clip).toEqual(active?.bounds);
  }
  expect(initial.nodes.find(node=>node.id==="active_system.value_mono")?.text).toBe("G54");
 } finally {driver.runtime.dispose();}
});

it("explains laser Z-origin blockers without sending a zero request", async () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",
  viewport:{...config().viewport,width:360,height:360,shape:"round"}});
 const reading = {value:1,unit:"mm",observed_at:1000,validity:"known" as const};
 const snapshot:MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,
  capabilities:{work_offset:true,jog:true},configured_axes:{X:"left",Y:"back",Z:"lift"},
  axes:{left:reading,back:reading,lift:reading},outputs:{},temperatures:{},
  job:{state:"idle"},alarms:[],work_offset:{...reading,unit:"index",value:2},
 };
 const open_origin = async () => {
  const focus_effects = await deliver_authored(driver,
   request_controller_screen(driver,"laser","laser-focus.yaml"));
  const focus = frame(focus_effects);
  const target = focus.nodes.find(node => node.text === "Set G55 Z origin…");
  if (!target) throw new Error("Missing the G55 Z origin review route");
  const focused = driver.send({kind:"input",event:{kind:"focus",node_id:target.id,
   timestamp:driver.now+1,source:"button",repeat:false}});
  expect(focused.some(effect => effect.kind === "machine_request")).toBe(false);
  const navigation = driver.send({kind:"input",event:{kind:"activate",source:"button",
   timestamp:driver.now+1,repeat:false}});
  expect(navigation.some(effect => effect.kind === "machine_request")).toBe(false);
  const request = navigation.find(effect => effect.kind === "read_content");
  if (!request || request.kind !== "read_content") throw new Error("Missing the origin review request");
  const effects = await deliver_authored(driver,request);
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(request.screen_arguments).toMatchObject({system:"G55",scope:"z"});
  return frame(effects);
 };
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const matching = await open_origin();
  expect(matching.nodes.some(node => node.text?.includes("Active coordinate system"))).toBe(false);
  const action = matching.nodes.find(node => node.text === "Zero G55 Z");
  if (!action) throw new Error("Missing the guarded G55 Z action");
  expect(action.interaction.enabled).toBe(true);

  const alarm_effects = driver.send({kind:"machine_snapshot",snapshot:{...snapshot,machine_state:"Alarm"}});
  expect(alarm_effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const alarm = frame(alarm_effects);
  expect(alarm.nodes.some(node => node.text === "ALARM")).toBe(true);
  expect(alarm.nodes.some(node => node.text?.includes("Controller halted. Check before unlocking."))).toBe(true);
  expect(alarm.nodes.some(node => node.text === "Review alarm")).toBe(false);
  expect(alarm.nodes.some(node => node.text === "Zero G55 Z")).toBe(false);

  const idle_effects = driver.send({kind:"machine_snapshot",snapshot});
  expect(idle_effects.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(idle_effects).nodes.some(node => node.text?.includes("Active coordinate system"))).toBe(false);
  const changed = frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,
   work_offset:{...snapshot.work_offset!,value:1}}}));
  expect(changed.nodes.some(node => node.text?.includes("Reopen this origin review before zeroing"))).toBe(true);
  expect(changed.nodes.find(node => node.text === "Zero G55 Z")?.interaction.enabled).toBe(false);

  const returned = driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}});
  expect(returned.some(effect => effect.kind === "machine_request")).toBe(false);
  driver.send({kind:"machine_snapshot",snapshot});
  await open_origin();
  const stale = frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,
   work_offset:{...snapshot.work_offset!,validity:"stale"}}}));
  expect(stale.nodes.some(node => node.text?.includes("Reopen this origin review before zeroing"))).toBe(true);
  expect(stale.nodes.find(node => node.text === "Zero G55 Z")?.interaction.enabled).toBe(false);
 } finally {driver.runtime.dispose();}
});
