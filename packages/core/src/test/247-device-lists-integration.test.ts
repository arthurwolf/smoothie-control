// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineInterfaceProfile, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small"];
const heaterViewports = [
 {label:"short rectangle",width:450,height:200,shape:"rect" as const},
 {label:"large rectangle",width:800,height:480,shape:"rect" as const},
 {label:"round panel",width:360,height:360,shape:"round" as const},
 {label:"narrow panel",width:300,height:200,shape:"rect" as const},
 {label:"micro landscape",width:400,height:140,shape:"rect" as const},
 {label:"long bar",width:640,height:172,shape:"rect" as const},
 {label:"portrait panel",width:500,height:800,shape:"rect" as const},
];
const heaterCases = families.flatMap(family => {
 const sizes = family === "universal-large" ? [heaterViewports[1]!,heaterViewports[5]!] : heaterViewports;
 return sizes.map(size => [family,size] as const);
});
const fanAlertViewports = [
 {label:"round 360",width:360,height:360,shape:"round" as const},
 {label:"compact 256",width:256,height:144,shape:"rect" as const},
 {label:"wide 800",width:800,height:480,shape:"rect" as const},
];
const fanAlertCases = families.flatMap(family => {
 const sizes = family === "universal-large" ? [fanAlertViewports[2]!,fanAlertViewports[0]!] : fanAlertViewports.slice(0,2);
 return sizes.map(size => [family,size] as const);
});

for(const [family,size] of fanAlertCases) it(`${family} distinguishes unavailable from unreported fan output control at ${size.label}`, async () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,
  width:size.width,height:size.height,shape:size.shape},controls:"two_button"});
 const device = {id:"fan0",label:"Fan 0",kind:"fan",unit:"pwm",role:"",controllable:true};
 const snapshot:MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1,
  capabilities:{set_output:true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},
  interface_profile:{status:"ready",source:"fixture",printer:true,cnc:true,laser:true,plotter:true,lathe:true,
   extruder:true,heated_bed:true,spindle:true,probe:true,fan:true,hotend_output:"",bed_output:"",fan_output:"",
   spindle_output:"",hotend_unit:"celsius",bed_unit:"celsius",fan_unit:"pwm",spindle_unit:"normalized",
   tool_count:1,unmapped_count:0,devices:[device]},
 };
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const opened=await deliver_authored(driver,request_controller_screen(driver,family,"fans.yaml"));
  expect(opened.filter(effect=>effect.kind==="machine_request" || effect.kind==="diagnostic")).toEqual([]);
  expect(frame(opened).nodes.some(node=>node.text==="Output control unavailable"||
   node.text==="Output control not reported")).toBe(false);

  for(const [capabilities,expected] of [
   [{set_output:false},"Output control unavailable"],
   [{},"Output control not reported"],
  ] as const){
   const effects=driver.send({kind:"machine_snapshot",snapshot:{...snapshot, timestamp:driver.now+1, capabilities} as MachineSnapshot});
   expect(effects.filter(effect=>effect.kind==="machine_request")).toEqual([]);
   const nodes=frame(effects).nodes;
   expect(nodes.find(node=>node.id==="locked-set-output.message")?.text).toBe(expected);
   expect(nodes.find(node=>node.id==="fan_control_0")?.interaction.enabled).toBe(false);
   expect(nodes.some(node=>node.text===(expected==="Output control unavailable"
    ?"Output control not reported":"Output control unavailable"))).toBe(false);
  }
 }finally{driver.runtime.dispose();}
});
it.each(families)("%s keeps missing-reading Off feedback with the requested switch after reordering", async family => {
 const wide = family === "universal-large";
 const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport: {
  ...config().viewport, width: wide ? 1024 : 320, height: wide ? 600 : 240,
 }});
 const devices = ["lamp", "pump"].map(id => ({
  id, label: id, kind: "switch", unit: "switch", role: "", controllable: true,
 }));
 /** Reorder the same two identities without reporting the state of either output. */
 function report(reversed: boolean): MachineSnapshot {
  return {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: driver.now + 1,
   capabilities: {set_output: true}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"},
   interface_profile: {
    status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0,
    printer: false, cnc: true, laser: false, plotter: false, lathe: false,
    extruder: false, heated_bed: false, spindle: false, probe: false, fan: false,
    hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
    hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
    devices: reversed ? [...devices].reverse() : devices,
   },
  };
 }
 /** Only the lamp may own the delivery message, even when it moves to the second row. */
 function receipt(view: ReturnType<typeof frame>, index: 0 | 1, text: string): void {
  expect(view.nodes.find(n => n.id === "switch_name_" + index)?.text).toBe("lamp");
  expect(view.nodes.find(n => n.id === "switch_name_" + (1 - index))?.text).toBe("pump");
  const results = view.nodes.filter(n => /^output_result_\d+$/.test(n.id));
  expect(results.map(n => [n.id, n.text])).toEqual([["output_result_" + index, text]]);
  const result = results[0]!;
  expect(result.bounds.height).toBeGreaterThan(0);
  expect(result.bounds.width).toBeGreaterThan(0);
  expect(result.clip).toEqual(result.bounds);
 }
 const key = () => ({source: "button" as const, repeat: false, timestamp: driver.now + 1});
 try {
  driver.send({kind: "machine_snapshot", snapshot: report(false)});
  const loaded = await deliver_authored(driver, request_controller_screen(driver, family, "switches.yaml"));
  expect(loaded.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
  const idle = frame(loaded).nodes;
  expect(idle.filter(n => /^output_result_\d+$/.test(n.id))).toHaveLength(0);
  expect(idle.some(n => /^(switch_|output_)/.test(n.id) && n.text === "Unknown")).toBe(false);
  expect(idle.find(n => n.id === "switch_off_0")?.interaction.enabled).toBe(true);
  const focus = driver.send({kind: "input", event: {kind: "focus", node_id: "switch_off_0", ...key()}});
  expect(focus.some(e => e.kind === "machine_request")).toBe(false);
  const sent = driver.send({kind: "input", event: {kind: "activate", ...key()}});
  const requests = sent.filter(e => e.kind === "machine_request");
  expect(requests.map(e => e.intent)).toEqual([{kind: "set_output", output_id: "lamp", unit: "switch", value: 0}]);
  receipt(frame(sent), 0, "Sending…");
  const moved = driver.send({kind: "machine_snapshot", snapshot: report(true)});
  expect(moved.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
  receipt(frame(moved), 1, "Sending…");
  const denied = driver.send({kind: "machine_completed", key: requests[0]!.key, delivery_state: "not_sent",
   result: {ok: false, error: {code: "permission_denied", message: "Synthetic refusal", retryable: false}}});
  expect(denied.some(e => e.kind === "machine_request")).toBe(false);
  receipt(frame(denied), 1, "Not sent");
  const restored = driver.send({kind: "machine_snapshot", snapshot: report(false)});
  expect(restored.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
  receipt(frame(restored), 0, "Not sent");
  for (const delivery_state of ["sent_unacknowledged", "acknowledged"] as const) {
   driver.send({kind: "input", event: {kind: "focus", node_id: "switch_off_0", ...key()}});
   const retry = driver.send({kind: "input", event: {kind: "activate", ...key()}});
   const attempts = retry.filter(e => e.kind === "machine_request");
   expect(attempts.map(e => e.intent)).toEqual([{kind: "set_output", output_id: "lamp", unit: "switch", value: 0}]);
   receipt(frame(retry), 0, "Sending…");
   const completed = driver.send({
    kind: "machine_completed", key: attempts[0]!.key, delivery_state,
    result: delivery_state === "acknowledged" ? {ok: true, value: null}
     : {ok: false, error: {code: "timeout", message: "Synthetic timeout", retryable: false}},
   });
   expect(completed.some(e => e.kind === "machine_request")).toBe(false);
   const view = frame(completed);
   receipt(view, 0, delivery_state === "acknowledged" ? "Accepted" : "Unconfirmed");
   // Even an acknowledged request is not a switch reading.
   expect(view.nodes.find(n => n.id === "switch_unavailable_0.label")?.text).toBe("No reading");
   expect(view.nodes.some(n => n.id === "switch_switch_0.hit")).toBe(false);
  }
 } finally { driver.runtime.dispose(); }
});

const lists = [
 ["fans", "fan", "pwm", "fan_row"],
 ["switches", "switch", "switch", "switch_row"],
 ["heaters", "heater", "celsius", "heater_open"],
 ["spindles", "spindle", "normalized", "spindle_open"],
] as const;

for (const [page, kind, unit, row] of lists) {
 const cases = families.flatMap(family => {
  const compact = family !== "universal-large" && (kind === "fan" || kind === "switch");
  return (compact ? [false, true] : [false]).map(micro => [family, micro] as const);
 });
 it.each(cases)("%s distinguishes absent " + page + " without sending commands (micro panel %s)", async (family, micro) => {
  const small = family === "universal-small";
  const viewport = micro ? { ...config().viewport, width: 256, height: 144, shape: "rect" as const }
   : { ...config().viewport, width: small ? 360 : 800, height: small ? 360 : 480,
   shape: small ? "round" as const : "rect" as const };
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
  /** Send only synthetic profile information and never dispatch a machine effect. */
  function report(status: MachineInterfaceProfile["status"], count: number, {
   unmapped_count = 0, outputs = {},
  }: {unmapped_count?: number; outputs?: MachineSnapshot["outputs"]} = {}) {
   const devices = Array.from({ length: count }, (_, i) => ({
    id: kind + i, label: kind + " " + i, kind, unit, role: kind === "heater" ? "bed" : "", controllable: true,
   }));
   const snapshot: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: driver.now + 1,
    capabilities: { set_output: true }, axes: {}, outputs, alarms: [], job: { state: "idle" },
    temperatures: kind === "heater" ? {
     heater0: { value: 0, unit: "celsius", validity: "known", observed_at: 1 },
     heater1: { value: 87, unit: "celsius", validity: "stale", observed_at: 1 },
     heater2: { value: 160, unit: "fahrenheit", validity: "known", observed_at: 1 },
    } : {},
    targets: kind === "heater" ? {
     heater0: { value: 0, unit: "celsius", validity: "known", observed_at: 1 },
     heater1: { value: 72, unit: "celsius", validity: "stale", observed_at: 1 },
     heater2: { value: 160, unit: "fahrenheit", validity: "known", observed_at: 1 },
     heater15: { value: 81.5, unit: "celsius", validity: "known", observed_at: 1 },
    } : {},
    interface_profile: { status, source: "fixture", printer: true, cnc: true, laser: true, plotter: true, lathe: true,
     extruder: true, heated_bed: true, spindle: true, probe: true, fan: true, hotend_output: "",
     bed_output: kind === "heater" && count > 0 ? "heater0" : "",
     fan_output: "", spindle_output: "", hotend_unit: "celsius", bed_unit: "celsius", fan_unit: "pwm",
     spindle_unit: "normalized", tool_count: 1, unmapped_count, devices },
   };
   const effects = driver.send({ kind: "machine_snapshot", snapshot });
   expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
   return effects;
  }
  try {
   report("loading", 0);
   const request = request_controller_screen(driver, family, page + ".yaml");
   const loaded = await deliver_authored(driver, request);
   expect(loaded.filter(effect => effect.kind === "diagnostic" || effect.kind === "machine_request")).toEqual([]);
   const loading = frame(loaded).nodes.find(n => n.text === "Reading configuration…")!;
   expect(loading.clip).toEqual(loading.bounds);
   const failure = frame(report("error", 0)).nodes.find(n => n.text === "Cannot read configuration")!;
   expect(failure.clip).toEqual(failure.bounds);
   for (const count of [1, 3, 16, 0]) {
    const view = frame(report("ready", count));
    expect(view.nodes.filter(n => n.id.startsWith(row + "_") && /^\d+$/.test(n.id.slice(row.length + 1)))).toHaveLength(count);
    const empty = view.nodes.find(n => n.text === (kind === "heater" ? "No bed heaters available" : "No " + page + " available"));
    if (count === 0) expect(empty!.clip).toEqual(empty!.bounds);
    else expect(empty).toBeUndefined();
    if (kind === "heater" && count === 16) {
     expect(view.nodes.filter(n => n.id.startsWith("heater_open_")).slice(0, 4).map(n => n.text))
      .toEqual(["heater 0", "heater 1", "heater 2", "heater 3"]);
     expect(view.nodes.find(n => n.id === "heater_temperature_0.value")?.text).toBe("0");
     expect(view.nodes.find(n => n.id === "heater_temperature_0.unit")?.text).toBe("°C");
     expect(view.nodes.some(n => n.id === "heater_temperature_status_0")).toBe(false);
     for (const [index, reason] of [[1, "Stale"], [2, "Wrong unit"], [3, "No reading"]] as const) {
      expect(view.nodes.find(n => n.id === `heater_temperature_status_${index}`)?.text).toBe(reason);
      expect(view.nodes.some(n => n.id === `heater_temperature_${index}.value`)).toBe(false);
     }
     expect(view.nodes.filter(n => n.id.startsWith("heater_target_")).slice(0, 4).map(n => n.text))
      .toEqual(["Target 0 °C", "Target stale", "Target unit mismatch", "No target reading"]);
     expect(view.nodes.find(n => n.id === "heater_target_15")?.text).toBe("Target 81.5 °C");
    }
   }
   if (kind === "switch") {
    const unavailable = frame(report("ready", 0, {unmapped_count: 2}));
    const warning = unavailable.nodes.find(n => n.id === "unmapped_outputs.text")!;
    const message = unavailable.nodes.find(n => n.id === "device_list_status.title")!;
    expect(warning.text).toBe("2 unmapped outputs");
    expect(warning.clip).toEqual(warning.bounds);
    expect(message.text).toBe("No switches available");
    expect(message.clip.height).toBeGreaterThan(0);
    expect(message.clip).toEqual(message.bounds);
    expect(message.bounds.y).toBeGreaterThanOrEqual(warning.bounds.y + warning.bounds.height);
    const partial = frame(report("ready", 16, {unmapped_count: 2}));
    const remaining = partial.nodes.find(n => n.id === "unmapped_outputs.text")!;
    expect(remaining.text).toBe("2 unmapped outputs");
    expect(remaining.clip).toEqual(remaining.bounds);
    expect(partial.nodes.some(n => n.id === message.id)).toBe(false);
    expect(partial.nodes.filter(n => /^switch_row_\d+$/.test(n.id))).toHaveLength(16);
    const populated = frame(report("ready", 16));
    expect(populated.nodes.some(n => n.id === "unmapped_outputs" || n.id === message.id)).toBe(false);
    const off = populated.nodes.filter(n => /^switch_off_\d+$/.test(n.id));
    expect(populated.nodes.some(n => /^output_result_\d+$/.test(n.id))).toBe(false);
    expect(off).toHaveLength(16);
    if (micro) {
     const first = off.find(button => button.id === "switch_off_0")!;
     expect(first.clip).toEqual(first.bounds);
    }
    for (const button of off) expect(button.asset?.path).toBe("shared/icons/power.png");
    expect(populated.nodes.some(n => /^switch_switch_\d+$/.test(n.id))).toBe(false);
    // Missing readings expose the individual Off buttons. Focus must never operate an output.
    for (const index of [15, 0]) {
     const node_id = "switch_off_" + index;
     const effects = driver.send({ kind: "input", event: {
      kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false,
     } });
     expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
     const button = frame(effects).nodes.find(n => n.id === node_id)!;
     expect(button.interaction.focused).toBe(true);
     expect(button.clip).toEqual(button.bounds);
    }
    const reading = {unit: "switch", validity: "known", observed_at: driver.now + 1} as const;
    const known = frame(report("ready", 2, {outputs: {
     switch0: {...reading, value: 0}, switch1: {...reading, value: 1},
    }}));
    expect(known.nodes.some(n => /^output_result_\d+$/.test(n.id))).toBe(false);
    expect(known.nodes.some(n => /^output_status_\d+$/.test(n.id))).toBe(false);
    for (const index of [0, 1]) {
     const id = "switch_switch_" + index;
     expect(known.nodes.some(n => n.id === "switch_off_" + index)).toBe(false);
     expect(known.nodes.find(n => n.id === id + ".hit")?.interaction.enabled).toBe(true);
     expect(known.nodes.some(n => n.id === id + ".thumb")).toBe(index === 0);
     expect(known.nodes.some(n => n.id === id + ".thumb_on")).toBe(index === 1);
    }
    const lost = frame(report("ready", 2, {outputs: {switch1: {...reading, value: 1}}}));
    expect(lost.nodes.find(n => n.id === "switch_off_0")?.asset?.path).toBe("shared/icons/power.png");
    expect(lost.nodes.some(n => n.id === "switch_switch_0")).toBe(false);
    expect(lost.nodes.some(n => n.id === "switch_switch_1.thumb_on")).toBe(true);
    expect(lost.nodes.some(n => n.id === "switch_off_1")).toBe(false);
    const cleared = frame(report("ready", 0)).nodes.find(n => n.id === message.id)!;
    expect(cleared.clip).toEqual(cleared.bounds);
   }
   if (kind === "heater") {
    report("ready", 16);
    const revealed = frame(driver.send({kind: "input", event: {kind: "focus", node_id: "heater_open_15",
     source: "button", timestamp: driver.now + 1, repeat: false}}));
    const button = revealed.nodes.find(n => n.id === "heater_open_15")!;
    expect(button.clip).toEqual(button.bounds);
    const x = button.clip.x + button.clip.width / 2;
    const y = button.clip.y + button.clip.height / 2;
    const effects = (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
     kind: "input", event: {kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false},
    }));
    expect(effects.some(e => e.kind === "machine_request")).toBe(false);
    expect(effects.find(e => e.kind === "read_content")?.path).toMatch(/heater-presets\.yaml$/);
   }
  } finally {
   driver.runtime.dispose();
  }
 });
}

for (const [family,size] of heaterCases) it(`${family} keeps chamber heaters out of the bed preset route at ${size.label}`, async () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,
  width:size.width,height:size.height,shape:size.shape},controls:"two_button"});
 const snapshot:MachineSnapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1,capabilities:{set_output:true},
  axes:{},outputs:{},alarms:[],job:{state:"idle"},
  temperatures:{chamber0:{value:40,unit:"celsius",validity:"known",observed_at:1},
   bed0:{value:22,unit:"celsius",validity:"known",observed_at:1},
   bed1:{value:45,unit:"celsius",validity:"known",observed_at:1}},
  targets:{chamber0:{value:55,unit:"celsius",validity:"known",observed_at:1},
   bed0:{value:0,unit:"celsius",validity:"known",observed_at:1},
   bed1:{value:80,unit:"celsius",validity:"known",observed_at:1}},
  interface_profile:{status:"ready",source:"fixture",printer:true,cnc:true,laser:true,plotter:true,lathe:true,
   extruder:false,heated_bed:true,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"bed0",
   fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"celsius",fan_unit:"",spindle_unit:"",
   tool_count:0,unmapped_count:0,devices:[
    {id:"chamber0",label:"Chamber",kind:"heater",unit:"celsius",role:"chamber",controllable:true},
    {id:"bed0",label:"Bed",kind:"heater",unit:"celsius",role:"bed",controllable:true},
    {id:"bed1",label:"Second bed",kind:"heater",unit:"celsius",role:"bed",controllable:true},
   ]},
 };
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const request=request_controller_screen(driver,family,"heaters.yaml");
  const view=frame(await deliver_authored(driver,request));
  expect(view.nodes.find(node=>node.id==="heater_open_0")).toBeUndefined();
  expect(view.nodes.find(node=>node.id==="heater_target_0")).toBeUndefined();
  expect(view.nodes.some(node=>node.id==="heater_temperature_0" || node.id==="heater_temperature_status_0")).toBe(false);
  /** Verify that the displayed measurement, target and action all belong to this bed. */
  function checkBed(current: ReturnType<typeof frame>, index: 1 | 2): void {
   expect(current.nodes.find(node=>node.id===`heater_open_${index}`)?.text).toBe(index===1?"Bed":"Second bed");
   expect(current.nodes.find(node=>node.id===`heater_temperature_${index}.value`)?.text).toBe(index===1?"22":"45");
   expect(current.nodes.find(node=>node.id===`heater_temperature_${index}.unit`)?.text).toBe("°C");
   expect(current.nodes.find(node=>node.id===`heater_target_${index}`)?.text).toBe(index===1?"Target 0 °C":"Target 80 °C");
  }
  checkBed(view, 1);
  checkBed(view, 2);
  const profile = snapshot.interface_profile;
  const chamber = profile?.devices?.[0];
  if (!profile || !chamber) throw Error("Missing chamber fixture");
  const chamberOnly:MachineSnapshot = {...snapshot,timestamp:2,interface_profile:{...profile,
   bed_output:"",devices:[chamber]}};
  const noBed=frame(driver.send({kind:"machine_snapshot",snapshot:chamberOnly}));
  const empty=noBed.nodes.find(node=>node.text==="No bed heaters available");
  expect(empty?.clip).toEqual(empty?.bounds);
  expect(noBed.nodes.some(node=>node.id.startsWith("heater_open_")||node.id.startsWith("heater_target_")||node.id.startsWith("heater_temperature_"))).toBe(false);
  for (const index of [1,2] as const) {
   const routeDriver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,
    width:size.width,height:size.height,shape:size.shape},controls:"two_button"});
   try {
    routeDriver.send({kind:"machine_snapshot",snapshot});
    const routeScreen=await deliver_authored(routeDriver,request_controller_screen(routeDriver,family,"heaters.yaml"));
    checkBed(frame(routeScreen), index);
    const focused=routeDriver.send({kind:"input",event:{kind:"focus",node_id:`heater_open_${index}`,source:"button",
     timestamp:routeDriver.now+1,repeat:false}});
    expect(focused.filter(effect=>effect.kind==="machine_request")).toEqual([]);
    const opened=routeDriver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:routeDriver.now+1,repeat:false}});
    expect(opened.filter(effect=>effect.kind==="machine_request")).toEqual([]);
    const route=opened.find(effect=>effect.kind==="read_content");
    expect(route?.kind).toBe("read_content");
    if(route?.kind!=="read_content")throw new Error("Missing bed preset route");
    expect(route.path).toMatch(/heater-presets\.yaml$/);
    expect(route.screen_arguments).toEqual({device:String(index),heater:"bed"});
    if (size.width === 800 && size.height === 480) {
     const loaded = await deliver_authored(routeDriver, route);
     expect(loaded.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
     const presets = frame(loaded);
     const shift = family === "universal-large" ? 16 : 0;
     const target = `n${35 + shift}.value`;
     const preset = `n${25 + shift}`;
     expect(presets.nodes.find(node => node.id === target)?.text).toBe(`bed${index - 1}`);
     expect(presets.nodes.find(node => node.id === preset)?.interaction.enabled).toBe(true);
     routeDriver.send({kind:"input",event:{kind:"focus",node_id:preset,source:"button",
      timestamp:routeDriver.now+1,repeat:false}});
     const devices = profile.devices;
     if (!devices) throw Error("Missing mapped beds");
     if (index === 1) {
      const reordered = routeDriver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:4,
       interface_profile:{...profile,devices:[chamber,devices[2]!,devices[1]!]}}});
      expect(reordered.some(effect => effect.kind === "machine_request")).toBe(false);
      expect(frame(reordered).nodes.find(node => node.id === preset)?.interaction.enabled).toBe(false);
     }
     const pressed = routeDriver.send({kind:"input",event:{kind:"activate",source:"button",
      timestamp:routeDriver.now+1,repeat:false}});
     expect(pressed.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
      .toEqual(index === 1 ? [] : [{kind:"set_output",output_id:"bed1",unit:"celsius",value:60}]);
    }
   } finally { routeDriver.runtime.dispose(); }
  }
 } finally {
  driver.runtime.dispose();
 }
});
