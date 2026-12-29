// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, deliver_authored, frame, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal"];

const snapshot = {
  session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,job:{state:"unknown"},
  capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],
  interface_profile:{status:"ready",source:"fixture",printer:true,extruder:true,fan:true,
   cnc:false,laser:false,plotter:false,lathe:false,heated_bed:false,spindle:false,probe:true,
   hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",
   fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0},
} satisfies MachineSnapshot;

it.each([...families, "universal-small"])("%s keeps long-bar input values larger than their labels", async family => {
 const viewport = {...config().viewport, width:640, height:172, shape:"rect" as const, orientation:"landscape" as const};
 const driver = new Driver({registry:COMPONENT_REGISTRY, viewport, controls:"two_button"});
 const readings = [
  ["n9","n10","triggered"], ["n12","n13","closed"], ["n15","n16","off"], ["n18","n19","on"],
 ] as const;
 try {
  driver.send({kind:"machine_snapshot", snapshot});
  const initial = await deliver_authored(driver,request_controller_screen(driver,family,"live-inputs.yaml"));
  const populated = driver.send({kind:"machine_snapshot", snapshot:{
   ...snapshot, timestamp:1001, probe:"triggered", door:"closed", coolant:"off", light:"on",
  }});
  for (const effects of [initial,populated]) {
   expect(effects.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
   const view = frame(effects);
   const refresh = view.nodes.find(n => n.id === "n6");
   if (!refresh) throw Error("Missing long-bar refresh action");
   expect(refresh.clip).toEqual(refresh.bounds);
   for (const [label_id,value_id,reading] of readings) {
    const label = view.nodes.find(n => n.id === label_id);
    const value = view.nodes.find(n => n.id === value_id);
    if (!label || !value) throw Error("Missing input pair " + value_id);
    expect(label.style.text_role).toBe("caption");
    expect(value.style.text_role).toBe("body");
    expect(value.text).toBe(effects === initial ? "No reading" : reading);
    expect(label.clip).toEqual(label.bounds);
    expect(value.clip).toEqual(value.bounds);
    expect(value.bounds.y).toBeGreaterThanOrEqual(label.bounds.y + label.bounds.height);
    expect(value.bounds.y + value.bounds.height).toBeLessThanOrEqual(refresh.bounds.y);
   }
  }
  const hidden = frame(driver.send({kind:"machine_snapshot",snapshot:{
   ...snapshot, timestamp:1002, interface_profile:{...snapshot.interface_profile,probe:false},
  }}));
  expect(hidden.nodes.some(n => n.id === "n8" || n.id === "n10")).toBe(false);
  for (const id of ["n13","n16","n19"]) expect(hidden.nodes.find(n => n.id === id)?.text).toBe("No reading");
 } finally { driver.runtime.dispose(); }
});

it.each(families)("%s keeps wide Live inputs cards centered and Refresh above them", async family => {
 const viewport = { ...config().viewport, width: 800, height: 480, shape: "rect" as const };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  const request = request_controller_screen(driver,family,"live-inputs.yaml");
  const effects = await deliver_authored(driver,request);
  expect(effects.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
  const view: RenderFrame = frame(effects);
  const node = (id: string) => {
   const result = view.nodes.find(item => item.id === id);
   if (!result) throw new Error(`Missing Live inputs node ${id}`);
   return result;
  };

  const refresh = node("n6");
  expect(refresh.text).toBe("Refresh");
  expect(refresh.clip).toEqual(refresh.bounds);
  expect(refresh.bounds.height).toBeGreaterThanOrEqual(64);
  const readings = [["n8","n9","n10","Probe"],["n11","n12","n13","Door"],
   ["n14","n15","n16","Coolant"],["n17","n18","n19","Light"]] as const;
  for (const [cardId,labelId,valueId,labelText] of readings) {
   const card=node(cardId), label=node(labelId), value=node(valueId);
   expect(card.clip).toEqual(card.bounds);
   expect(card.style.radius).toBeGreaterThan(0);
   expect(card.style.background).not.toBe("transparent");
   expect(label.text).toBe(labelText);
   expect(label.text_align).toBe("center");
   expect(label.style.text_role).toBe("medium_caption");
   expect(label.style.foreground).not.toBe(value.style.foreground);
   expect(value.text).toBe("No reading");
   expect(value.text_align).toBe("center");
   expect(value.style.text_role).toBe("medium_section");
  }
  expect(refresh.bounds.y).toBeLessThan(node("n8").bounds.y);
  expect(view.nodes.some(item => item.id.startsWith("symbol_n"))).toBe(false);
 } finally { driver.runtime.dispose(); }
});

for (const [width, height] of [[700,400], [800,600], [1024,600], [1280,800]] as const) {
 it(`Universal Large separates Live inputs values from labels at ${width} × ${height}`, async () => {
  const viewport = {...config().viewport, width, height, shape:"rect" as const, orientation:"landscape" as const};
  const driver = new Driver({registry:COMPONENT_REGISTRY, viewport, controls:"two_button"});
  const readings = [
   ["n24","n25","n26","triggered"], ["n27","n28","n29","closed"],
   ["n30","n31","n32","off"], ["n33","n34","n35","on"],
  ] as const;
  try {
   driver.send({kind:"machine_snapshot",snapshot});
   const initial = await deliver_authored(driver,request_controller_screen(driver,"universal-large","live-inputs.yaml"));
   const reported = {...snapshot, timestamp:1001, probe:"triggered", door:"closed", coolant:"off", light:"on"} as const;
   const populated = driver.send({kind:"machine_snapshot",snapshot:reported});
   const without_probe = driver.send({kind:"machine_snapshot",snapshot:{
    ...reported, timestamp:1002, interface_profile:{...snapshot.interface_profile,probe:false},
   }});
   for (const effects of [initial,populated,without_probe]) {
    expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
    const view = frame(effects);
    const refresh = view.nodes.find(n => n.id === "n22");
    if (!refresh) throw Error("Missing workspace refresh action");
    expect(refresh.text).toBe("Refresh");
    expect(refresh.clip).toEqual(refresh.bounds);
    for (const [card_id,label_id,value_id,reading] of readings) {
     const card = view.nodes.find(n => n.id === card_id);
     const label = view.nodes.find(n => n.id === label_id);
     const value = view.nodes.find(n => n.id === value_id);
     if (effects === without_probe && card_id === "n24") {
      expect([card,label,value]).toEqual([undefined,undefined,undefined]);
      continue;
     }
     if (!card || !label || !value) throw Error("Missing workspace input " + value_id);
     expect(card.clip).toEqual(card.bounds);
     expect(label.style.text_role).toBe("body");
     expect(value.style.text_role).toBe("section");
     expect(label.style.foreground).not.toBe(value.style.foreground);
     expect(value.text_align).toBe("center");
     expect(value.text).toBe(effects === initial ? "No reading" : reading);
     expect(label.clip).toEqual(label.bounds);
     expect(value.clip).toEqual(value.bounds);
     expect(value.bounds.width).toBeGreaterThan(0);
     expect(value.bounds.height).toBeGreaterThan(0);
     expect(value.bounds.y).toBeGreaterThanOrEqual(label.bounds.y + label.bounds.height);
     expect(value.bounds.y + value.bounds.height).toBeLessThanOrEqual(card.bounds.y + card.bounds.height);
     expect(card.bounds.y + card.bounds.height).toBeLessThanOrEqual(refresh.bounds.y);
    }
   }
   const focused = driver.send({kind:"input",event:{
    kind:"focus",node_id:"n22",source:"button",timestamp:driver.now+1,repeat:false,
   }});
   expect(focused.some(e => e.kind === "machine_request")).toBe(false);
   const activate = () => driver.send({kind:"input",event:{
    kind:"activate",source:"button",timestamp:driver.now+1,repeat:false,
   }});
   const sent = activate();
   const requests = sent.filter(e => e.kind === "machine_request");
   expect(requests.map(e => e.intent.kind)).toEqual(["refresh_status"]);
   expect(frame(sent).nodes.find(n => n.id === "n22")?.text).toBe("Checking…");
   expect(activate().some(e => e.kind === "machine_request")).toBe(false);
   const denied = driver.send({kind:"machine_completed", key:requests[0]!.key, delivery_state:"not_sent",
    result:{ok:false,error:{code:"permission_denied",message:"Synthetic refusal",retryable:false}}});
   expect(denied.some(e => e.kind === "machine_request")).toBe(false);
   expect(frame(denied).nodes.find(n => n.id === "n22")?.text).toBe("Not sent");
  } finally { driver.runtime.dispose(); }
 });
}
