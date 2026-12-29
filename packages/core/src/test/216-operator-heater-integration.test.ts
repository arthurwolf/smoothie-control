// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, failure, type CoreEffect, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { deliver_authored, config, Driver, frame, path_matches, screen } from "./runtime_helpers";

const layouts = [
 ["prepare.yaml", "Temperature", 360, 360, "round", false],
 ["prepare.yaml", "Temperature", 800, 480, "rect", true],
 ["tune.yaml", "Temperatures", 640, 172, "rect", false],
 ["tune.yaml", "Temperatures", 172, 640, "rect", true],
] as const;
const families = ["cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa", "smoothie-glcd", "universal", "universal-large", "universal-small"] as const;
// universal-large carries no layouts for narrow displays (size classes are pruned per set).
const cases = families.flatMap(family => layouts.filter(layout => family !== "universal-large" || layout[2] !== 172)
 .map(layout => [family, ...layout] as const));

it.each(cases)("%s opens mapped bed presets from %s at %s (%i × %i, %s, extruder %p)", async (family, entry, label, width, height, shape, extruder) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width, height, shape } });
 const source = new URL(`../../../../examples/interface-sets/${family}/`, import.meta.url);
 const profile = {
  status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0, printer: true, cnc: false, laser: false, plotter: false, lathe: false,
  extruder, heated_bed: true, spindle: false, probe: false, fan: false,
  hotend_output: "", bed_output: "plate", fan_output: "", spindle_output: "",
  hotend_unit: "", bed_unit: "celsius", fan_unit: "", spindle_unit: "",
 } as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { set_output: true }, axes: {}, outputs: {},
  temperatures: { plate: { value: 55, unit: "celsius", observed_at: 1000, validity: "known" } },
  targets: { plate: { value: 52, unit: "celsius", observed_at: 1000, validity: "known" } },
  job: { state: "idle" }, alarms: [], interface_profile: profile,
 };

 /** Resolve the package file requested by normal navigation. */
 const load = async (effects: readonly CoreEffect[], path: string): Promise<RenderFrame> => {
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const request = effects.find(effect => effect.kind === "read_content" && path_matches(effect.path, path));
  if (!request || request.kind !== "read_content") throw new Error(`Missing content request for ${path}`);
  return frame(await deliver_authored(driver, request));
 };

 /** Activate the authored control using focused panel-button input. */
 const activate = (rendered: RenderFrame, button_label: string): readonly CoreEffect[] => {
  const button = rendered.nodes.find(node => node.a11y.label === button_label && node.interaction.enabled);
  if (!button) throw new Error(`Missing enabled ${button_label} control`);
  const focused = frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: button.id, source: "button", timestamp: driver.now + 1, repeat: false,
  } }));
  expect(focused.focus_id).toBe(button.id);
  return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 };

 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  await load(driver.send({ kind: "start", interface_id: family, entry_screen: "home.yaml" }), "home.yaml");
  const origin = await load(driver.send({ kind: "navigate", target: entry, mode: "push" }), entry);
  const temperature = await load(activate(origin, label), "temperature.yaml");
  // Non-printer sets share one temperature screen with the printer sets: the machine profile alone decides.
   const hotend = extruder;
   expect(temperature.nodes.some(node => node.a11y.label === "Hotend")).toBe(hotend);
  const heater = await load(activate(temperature, "Heated bed"), "heater-presets.yaml");
  /** A compact line includes its unit. A large temperature readout paints a separate unit. */
  function shows(view: RenderFrame, degrees: number): boolean {
   return view.nodes.some(node => node.kind === "text" && (node.text === degrees + " °C" ||
    (node.id.endsWith("_temperature.value") && node.text === degrees.toFixed(1) &&
     view.nodes.some(unit => unit.id === node.id.replace(/\.value$/, ".unit") && unit.text === "°C"))));
  }
  expect(shows(heater, 55)).toBe(true);
  if (width === 800) expect(heater.nodes.filter(node => node.id.endsWith("_temperature.value")).map(node => node.text)).toEqual(["55.0", "52.0"]);
  expect(shows(heater, 52)).toBe(true);
  const effects = activate(heater, "60 °C");
  expect(effects.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_output", output_id: "plate", value: 60, unit: "celsius" }]);
  const request = effects.find(effect => effect.kind === "machine_request");
  if (!request) throw new Error("Missing heater preset request");
  const pending = frame(effects);
  expect(pending.nodes.some(node => node.text === "Setpoint · sending")).toBe(true);
  expect(pending.nodes.find(node => node.a11y.label === "60 °C")?.interaction.enabled).toBe(false);
  expect(pending.nodes.find(node => node.a11y.label === "Off")?.interaction.enabled).toBe(true);
  const denied = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "not_sent",
   result: failure("fixture_denied", "Simulated host denied the heater preset"),
  }));
  expect(denied.nodes.some(node => node.text === "Setpoint request not sent")).toBe(true);
  expect(shows(denied, 55)).toBe(true);
  expect(denied.nodes.find(node => node.a11y.label === "60 °C")?.interaction.enabled).toBe(true);

  const stale_reading = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, temperatures: { plate: { value: 55, unit: "celsius", observed_at: 1000, validity: "stale" } },
  } });
  expect(stale_reading.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(stale_reading).nodes.some(node => node.text === "Stale")).toBe(true);
  expect(shows(frame(stale_reading), 55)).toBe(false);

  const unavailable: MachineSnapshot[] = [
   { ...snapshot, interface_profile: { ...profile, bed_output: "" } },
   { ...snapshot, interface_profile: { ...profile, bed_unit: "pwm" } },
   { ...snapshot, capabilities: {} },
  ];
  for (const observed of unavailable) {
   const changed = driver.send({ kind: "machine_snapshot", snapshot: observed });
   expect(changed.some(effect => effect.kind === "machine_request")).toBe(false);
   expect(frame(changed).nodes.find(node => node.a11y.label === "60 °C")?.interaction.enabled).toBe(false);
   if (observed.interface_profile?.bed_unit !== "celsius") {
    expect(shows(frame(changed), 52)).toBe(false);
   }
  }
  const active = driver.runtime.get_snapshot();
  const disconnected = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, connection_state: "disconnected" } });
  expect(disconnected.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  expect(frame(disconnected).nodes.some(node => node.a11y.label === "60 °C")).toBe(false);
  expect(shows(frame(disconnected), 52)).toBe(false);
  const restored = driver.send({ kind: "machine_snapshot", snapshot });
  expect(driver.runtime.get_snapshot().screen_instance_id).toBe(active.screen_instance_id);
  expect(frame(restored).nodes.find(node => node.a11y.label === "60 °C")?.interaction.enabled).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});

const draft_cases = families.flatMap(family => {
 const heaters = ["cnc","laser","plotter","lathe"].includes(family) ? ["bed"] : ["hotend","bed"];
 return heaters.flatMap(heater => (family === "universal-large" ? [600,800] : [480,800])
  .map(width => [family,heater,width] as const));
});

it.each(draft_cases)("%s keeps the unsent %s draft across Back at %i px", async (family,heater,width) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height:480}});
 const wide = family === "universal-large" && width === 800;
 const bed = heater === "bed";
 const editor = wide ? (bed ? "n47" : "n46") : (bed ? "n31" : "n30");
 const add = wide ? (bed ? "n63" : "n62") : (bed ? "n47" : "n46");
 const apply = wide ? (bed ? "n70" : "n69") : (bed ? "n54" : "n53");
 const value_id = bed ? "operator_bed_value" : "operator_hotend_value";
 const activate = (node_id:string):readonly CoreEffect[] => {
  driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",repeat:false,timestamp:driver.now+1}});
  const effects = driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}});
  expect(effects.filter(effect=>effect.kind==="machine_request" || effect.kind==="diagnostic")).toEqual([]);
  return effects;
 };
 const open = async (id:string,target:string):Promise<RenderFrame> => {
  const request = activate(id).find(effect=>effect.kind==="read_content");
  if (!request || !path_matches(request.path,target)) throw Error("Missing heater route "+target);
  const loaded = await deliver_authored(driver,request);
  expect(loaded.some(effect=>effect.kind==="machine_request")).toBe(false);
  return frame(loaded);
 };
 try {
  const snapshot = {
   session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{set_output:true},
   axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[],
   interface_profile:{status:"ready",source:"fixture",tool_count:1,unmapped_count:0,printer:true,
    cnc:false,laser:false,plotter:false,lathe:false,extruder:!bed,heated_bed:bed,spindle:false,probe:false,fan:false,
    hotend_output:bed?"":"nozzle",bed_output:bed?"plate":"",fan_output:"",spindle_output:"",
    hotend_unit:bed?"":"celsius",bed_unit:bed?"celsius":"",fan_unit:"",spindle_unit:""},
  } as const;
  driver.send({kind:"machine_snapshot",snapshot});
  const read = driver.send({kind:"start",interface_id:family,entry_screen:"fixture.yaml"}).find(effect=>effect.kind==="read_content");
  if (!read) throw Error("Missing synthetic heater opener");
  const opener = screen("fixture",[{kind:"button",id:"open",text:"Open",events:{
   activate:[{kind:"navigate",mode:"push",target:"heater-presets.yaml",arguments:{heater}}],
  }}]);
  driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes:new TextEncoder().encode(JSON.stringify(opener))});
  const parent = await open("open","heater-presets.yaml");
  expect(parent.nodes.find(node=>node.id===editor)?.text).toBe("Numeric setpoint");
  const preset_id = wide ? (bed ? "n36" : "n35") : (bed ? "n20" : "n19");
  const preset = parent.nodes.find(node=>node.id===preset_id);
  if (!preset?.interaction.enabled || !preset.clip.height) throw Error("Missing mapped heater preset");
  const touch = (kind:"pointer_down"|"pointer_up") => driver.send({kind:"input",event:{
   kind,id:1,source:"touch",timestamp:driver.now+1,repeat:false,
   x:preset.clip.x+preset.clip.width/2,y:preset.clip.y+preset.clip.height/2,
  }});
  const down = touch("pointer_down");
  expect(frame(down).focus_id).toBe(preset_id);
  const swapped = driver.send({kind:"machine_snapshot",snapshot:{...snapshot,interface_profile:{
   ...snapshot.interface_profile,...(bed ? {bed_output:"plate2"} : {hotend_output:"nozzle2"}),
  }}});
  const up = touch("pointer_up");
  expect([...down,...swapped,...up].filter(effect=>effect.kind==="machine_request")).toEqual([]);
  driver.send({kind:"machine_snapshot",snapshot});
  const blank = await open(editor,"output-setpoint.yaml");
  expect(blank.nodes.find(node=>node.id===apply)?.interaction.enabled).toBe(false);
  activate(add);
  const edited = frame(activate(add));
  expect(edited.nodes.find(node=>node.id===value_id)?.value).toBe(10);
  const restored = frame(activate(wide?"n101":"n85"));
  expect(restored.screen_instance_id).toBe(parent.screen_instance_id);
  expect(restored.nodes.find(node=>node.id===editor)?.text).toBe("Edit draft · 10 °C");
  const reopened = await open(editor,"output-setpoint.yaml");
  expect(reopened.nodes.find(node=>node.id===value_id)?.value).toBe(10);
  expect(reopened.nodes.find(node=>node.id===apply)?.interaction.enabled).toBe(true);
  const change = (next:MachineSnapshot):RenderFrame => {
   const effects = driver.send({kind:"machine_snapshot",snapshot:next});
   expect(effects.filter(effect=>effect.kind==="machine_request" || effect.kind==="diagnostic")).toEqual([]);
   return frame(effects);
  };
  const unrelated = change({...snapshot,timestamp:1001,interface_profile:{...snapshot.interface_profile,fan_output:"fan2"}});
  expect(unrelated.nodes.find(node=>node.id===value_id)?.value).toBe(10);
  const replacement = change({...snapshot,timestamp:1002,interface_profile:{...snapshot.interface_profile,
   ...(bed ? {bed_output:"plate2"} : {hotend_output:"nozzle2"})}});
  expect(replacement.nodes.find(node=>node.id===apply)?.interaction.enabled).toBe(false);
  const original = change({...snapshot,timestamp:1003});
  expect(original.nodes.find(node=>node.id===apply)?.interaction.enabled).toBe(false);
  expect(frame(activate(add)).nodes.find(node=>node.id===value_id)?.value).toBe(5);
  activate(wide?"n101":"n85");
  const next_session = change({...snapshot,timestamp:1004,session_id:2});
  expect(next_session.nodes.find(node=>node.id===editor)?.text).toBe("Numeric setpoint");
  expect((await open(editor,"output-setpoint.yaml")).nodes.find(node=>node.id===apply)?.interaction.enabled).toBe(false);
 } finally { driver.runtime.dispose(); }
});
