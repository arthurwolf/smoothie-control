// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small"];

/** A populated peripheral menu with independent spindle discovery and probe availability. */
function peripheral_snapshot(count:number, probe:boolean):MachineSnapshot {
 const devices = Array.from({length:count}, (_, index) => ({
  kind:"spindle", id:"s" + index, label:"Spindle " + index, unit:"normalized", role:"", controllable:true,
 }));
 return {
  session_id:1, connection_state:"connected", machine_state:"Idle", timestamp:1000, capabilities:{set_output:true},
  axes:{}, outputs:{}, temperatures:{}, job:{state:"idle"}, alarms:[],
  interface_profile:{
   status:"ready", source:"fixture", tool_count:1, unmapped_count:0, printer:true, cnc:true,
   laser:true, plotter:true, lathe:true, extruder:true, heated_bed:true, spindle:count > 0,
   probe, fan:true, hotend_output:"hotend", bed_output:"bed", fan_output:"cooling", spindle_output:count ? "s0" : "",
   hotend_unit:"celsius", bed_unit:"celsius", fan_unit:"pwm", spindle_unit:count ? "normalized" : "", devices,
  },
 };
}

it.each(families)("%s shares one spindle slot and keeps Probe reachable in the first three peripheral rows", async family => {
 // Exercise the narrow fallback on Universal Large, not its separate workspace rail.
 const narrow_workspace = family === "universal-large";
 const viewport = {...config().viewport, width:narrow_workspace ? 600 : 320, height:narrow_workspace ? 400 : 240,
  shape:"rect" as const, orientation:"landscape" as const};
 const local = narrow_workspace || family === "universal-small";
 const companion = new Map([["laser","n13"], ["plotter","n14"], ["lathe","n15"]]).get(family);
 const beside_fan = ["cnc", "lathe", "laser", "plotter"].includes(family);
 const single_path = local ? "spindle.yaml" : beside_fan
  ? "shared/machine-v1/common/spindle.yaml" : "shared/machine-v1/common/spindle-alt.yaml";
 const probe_path = local ? "probe.yaml" : "shared/machine-v1/common/probe.yaml";
 const driver = new Driver({registry:COMPONENT_REGISTRY, viewport, controls:"two_button"});
 const key = () => ({source:"button" as const, repeat:false, timestamp:driver.now+1});
 try {
  driver.send({kind:"machine_snapshot", snapshot:peripheral_snapshot(0,false)});
  const menu = frame(await deliver_authored(driver,request_controller_screen(driver,family,"peripherals.yaml")));
  expect(menu.nodes.filter(n => ["n10","spindles_link","n12"].includes(n.id))).toHaveLength(0);
  const mapped = peripheral_snapshot(2,false);
  const profile = mapped.interface_profile;
  if (!profile) throw Error("Missing peripheral fixture profile");
  // A device list alone cannot make the spindle picker usable.
  const hidden = frame(driver.send({kind:"machine_snapshot",snapshot:{
   ...mapped, timestamp:1001+driver.now,
   interface_profile:{...profile, spindle:false, spindle_output:"", spindle_unit:"", fan:false, fan_output:"", fan_unit:""},
  }}));
  const unused_row = beside_fan ? "prow2" : "prow3";
  expect(hidden.nodes.filter(n => [unused_row,"n10","spindles_link","n12"].includes(n.id))).toHaveLength(0);
  // Older profiles only supply a spindle output and no device list.
  const legacy = frame(driver.send({kind:"machine_snapshot",snapshot:{
   ...mapped, timestamp:1001+driver.now, interface_profile:{...profile, devices:[]},
  }}));
  expect(legacy.nodes.filter(n => ["n10","spindles_link"].includes(n.id)).map(n => n.id)).toEqual(["n10"]);
  let slot: (typeof menu.nodes)[number]["bounds"] | undefined;
  for (const [count, id, path] of [[1,"n10",single_path], [2,"spindles_link","spindles.yaml"], [0,"n12",probe_path]] as const) {
   const effects = driver.send({kind:"machine_snapshot",snapshot:{...peripheral_snapshot(count,true), timestamp:1001+driver.now}});
   expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
   const view = frame(effects);
   const probe = view.nodes.find(n => n.id === "n12");
   if (!probe) throw Error("Missing Probe");
   expect(probe.clip).toEqual(probe.bounds);
   if (companion) {
    const tool = view.nodes.find(n => n.id === companion);
    if (!tool) throw Error("Missing machine-specific peripheral");
    expect(tool.clip).toEqual(tool.bounds);
    expect(tool.bounds.y).toBe(probe.bounds.y);
    expect(tool.bounds.x).toBeGreaterThan(probe.bounds.x + probe.bounds.width);
   }
   const alternatives = view.nodes.filter(n => n.id === "n10" || n.id === "spindles_link");
   expect(alternatives.map(n => n.id)).toEqual(count ? [id] : []);
   if (count) {
    const spindle = alternatives[0]!;
    const peer = beside_fan ? view.nodes.find(n => n.id === "n9") : probe;
    if (!peer) throw Error("Missing spindle row peer");
    expect(spindle.clip).toEqual(spindle.bounds);
    expect(spindle.bounds.y).toBe(peer.bounds.y);
    const [left,right] = beside_fan ? [peer,spindle] : [spindle,peer];
    expect(left.bounds.x + left.bounds.width).toBeLessThan(right.bounds.x);
    expect(left.bounds.width).toBeCloseTo(right.bounds.width,1);
    if (count === 2) {
     if (!slot) throw Error("Missing single-spindle bounds before the picker appeared");
     expect(spindle.bounds).toEqual(slot);
    }
   }
   // Focus can scroll the third row up by the engine's 8 px reveal margin.
   const focused = frame(driver.send({kind:"input",event:{kind:"focus",node_id:id,...key()}}));
   const target = focused.nodes.find(n => n.id === id);
   if (!target) throw Error("Missing focused peripheral");
   expect(target.clip).toEqual(target.bounds);
   const selected = driver.send({kind:"input",event:{kind:"activate",...key()}});
   expect(selected.some(e => e.kind === "machine_request")).toBe(false);
   const read = selected.find(e => e.kind === "read_content");
   if (!read) throw Error("Missing navigation for " + id);
   expect(read.path).toBe(path);
   const opened = frame(await deliver_authored(driver,read));
   expect(opened.screen_instance_id).not.toBe(menu.screen_instance_id);
   const back = frame(driver.send({kind:"input", event:{kind:"back",...key()}}));
   expect(back.screen_instance_id).toBe(menu.screen_instance_id);
   expect(back.focus_id).toBe(id);
   expect(back.nodes.find(n => n.id === id)?.bounds).toEqual(target.bounds);
   // Compare the same scroll position immediately before and after the device update.
   if (count === 1) slot = target.bounds;
  }
 } finally {
  driver.runtime.dispose();
 }
});

it.each(families)("%s reveals one configured fan without reserving the heater row", async family => {
 const wide = family === "universal-large";
 const viewport = { ...config().viewport, width: wide ? 1024 : 320, height: wide ? 600 : 240, shape: "rect" as const };
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport, controls:"two_button"});
 const profile = {
  status:"ready", source:"fixture", tool_count:0, unmapped_count:0, printer:true, cnc:false,
  laser:false, plotter:false, lathe:false, extruder:false, heated_bed:false, spindle:false,
  probe:false, fan:false, hotend_output:"", bed_output:"", fan_output:"", spindle_output:"",
  hotend_unit:"", bed_unit:"", fan_unit:"", spindle_unit:"",
 } as const;
 const snapshot: MachineSnapshot = {
  session_id:1, connection_state:"connected", machine_state:"Idle", timestamp:1000, capabilities:{set_output:true},
  axes:{}, outputs:{}, temperatures:{}, job:{state:"idle"}, alarms:[], interface_profile:profile,
 };
 const fan = wide ? "n24" : "n8";
 const empty = wide ? "n30" : "n14";
 const key = () => ({source:"button" as const, repeat:false, timestamp:driver.now+1});
 try {
  driver.send({kind:"machine_snapshot", snapshot});
  const initial = frame(await deliver_authored(driver, request_controller_screen(driver, family, "output-editors.yaml")));
  expect(initial.nodes.some(node => node.id === empty)).toBe(true);
  expect(initial.nodes.some(node => node.id === fan)).toBe(false);
  const updated = frame(driver.send({kind:"machine_snapshot", snapshot:{
   ...snapshot, timestamp:1001, interface_profile:{...profile, fan:true, fan_output:"cooling", fan_unit:"pwm"},
  }}));
  expect(updated.nodes.some(node => node.id === empty || node.id === "controls_row_1")).toBe(false);
  const button = updated.nodes.find(node => node.id === fan);
  if (!button) throw Error("Missing fan control");
  expect(button.clip).toEqual(button.bounds);
  expect(button.clip.width).toBeGreaterThan(viewport.width / 2);
  driver.send({kind:"input", event:{kind:"focus",node_id:fan,...key()}});
  const activate = driver.send({kind:"input", event:{kind:"activate",...key()}});
  expect(activate.some(effect => effect.kind === "machine_request")).toBe(false);
  const read = activate.find(effect => effect.kind === "read_content");
  if (!read) throw Error("Missing fan editor request");
  expect(read.screen_arguments).toMatchObject({output:"fan"});
  const editor = await deliver_authored(driver, read);
  expect(editor.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(editor).screen_instance_id).not.toBe(initial.screen_instance_id);
  const back = frame(driver.send({kind:"input",event:{kind:"back",...key()}}));
  expect(back.screen_instance_id).toBe(initial.screen_instance_id);
  expect(back.focus_id).toBe(fan);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(families)("%s reveals Settings on the last row of More controls and restores focus on return", async family => {
 const wide = family === "universal-large";
 const viewport = {...config().viewport, width:wide ? 1024 : 320, height:wide ? 600 : 240, shape:"rect" as const};
 const driver = new Driver({registry:COMPONENT_REGISTRY, viewport, controls:"two_button"});
 const last = wide ? "n29" : "n13";
 const key = () => ({source:"button" as const, repeat:false, timestamp:driver.now+1});
 try {
  driver.send({kind:"machine_snapshot",snapshot:{
   session_id:1, connection_state:"connected", machine_state:"Idle", timestamp:1000, capabilities:{},
   axes:{}, outputs:{}, temperatures:{}, job:{state:"idle"}, alarms:[],
  }});
  const initial = frame(await deliver_authored(driver, request_controller_screen(driver, family, "extensions.yaml")));
  if (!wide) {
   const scroll = (dy:number) => frame(driver.send({kind:"input", event:{
    kind:"scroll", node_id:"n5", dx:0, dy, source:"touch", timestamp:driver.now+1, repeat:false,
   }}));
   const revealed = scroll(500).nodes.find(node => node.id === last);
   if (!revealed) throw Error("Missing Settings after touch scroll");
   expect(revealed.clip).toEqual(revealed.bounds);
   scroll(-500);
  }
  const focus = driver.send({kind:"input",event:{kind:"focus",node_id:last,...key()}});
  expect(focus.some(effect => effect.kind === "machine_request")).toBe(false);
  const target = frame(focus).nodes.find(node => node.id === last);
  if (!target) throw Error("Missing focused Settings");
  expect(target.clip).toEqual(target.bounds);
  const select = driver.send({kind:"input",event:{kind:"activate",...key()}});
  expect(select.some(effect => effect.kind === "machine_request")).toBe(false);
  const read = select.find(effect => effect.kind === "read_content");
  if (!read) throw Error("Missing Settings route");
  expect(read.path).toBe("settings.yaml");
  const settings = frame(await deliver_authored(driver, read));
  expect(settings.screen_instance_id).not.toBe(initial.screen_instance_id);
  const back = frame(driver.send({kind:"input",event:{kind:"back",...key()}}));
  expect(back.screen_instance_id).toBe(initial.screen_instance_id);
  expect(back.focus_id).toBe(last);
  expect(back.nodes.find(node => node.id === last)?.clip).toEqual(target.clip);
 } finally {
  driver.runtime.dispose();
 }
});
