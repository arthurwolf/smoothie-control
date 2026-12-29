import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, supported_size } from "./runtime_helpers";

const families = ["cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-small", "universal-large"];
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1,
 axes: {}, outputs: {}, temperatures: {}, job: {state: "idle"}, alarms: [],
 capabilities: {"query.machine_config": true},
 interface_profile: {
  status: "ready", source: "fixture", printer: true, extruder: true, fan: true,
  cnc: false, laser: false, plotter: false, lathe: false, heated_bed: false, spindle: false, probe: false,
  hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
  hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "", tool_count: 0, unmapped_count: 0,
 },
};

it.each(families)("%s shows equipment only while its profile is ready", async family => {
 for (const [width, height] of [
  [360, 360], [172, 640], [640, 172], [600, 450], [800, 480],
  [480, 240], [240, 240], [320, 128], [480, 220],
 ] as const) {
  if (!supported_size(family, width, height)) continue;
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {
   ...config().viewport, width, height, shape: width === height ? "round" : "rect",
   orientation: width < height ? "portrait" : "landscape",
  }});
  try {
   const entry = driver.send({kind: "start", interface_id: family, entry_screen: "discovery.yaml"})
    .find(effect => effect.kind === "read_content");
   if (!entry || entry.kind !== "read_content") throw Error("Missing discovery route");
   driver.send({kind: "machine_snapshot", snapshot});
   const effects = await deliver_authored(driver, entry);
   expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
   const nodes = frame(effects).nodes;
   expect(nodes.some(n => n.id === "detected_group.title")).toBe(true);
   // The wide workspace also has menu link labels in the navigation rail.
   const group = nodes.findIndex(n => n.id === "detected_items");
   expect(group).toBeGreaterThan(-1);
   const labels = nodes.slice(group + 1).filter(n => n.id.endsWith(".label"));
   expect(labels.map(n => n.text)).toEqual(["Printer", "Extruder", "Fan"]);
   const profile = snapshot.interface_profile!;
   if (["cnc", "printer", "laser"].includes(family)) {
    const waiting = driver.send({kind:"machine_snapshot", snapshot:{...snapshot,
     capabilities:{"query.machine_config":false,"query.machine_config.manual_idle":true}}});
    const pending = frame(waiting).nodes;
    expect(pending.some(n=>n.text==="Waiting for idle motion and playback")).toBe(true);
    const read = pending.find(n=>n.kind==="button" && (n.id==="n6" || n.id==="n7"));
    expect(read?.interaction.enabled).toBe(false);
    const ready = frame(driver.send({kind:"machine_snapshot",snapshot})).nodes;
    expect(ready.find(n=>n.id===read?.id)?.interaction.enabled).toBe(true);
    expect(waiting.some(e=>e.kind==="machine_request")).toBe(false);
    for (const [delivery, ok, text] of [
     ["pending", false, "Reading configuration…"],
     ["not_sent", false, "Read request not sent"],
     ["outcome_unknown", false, "No confirmed reply"],
     ["acknowledged", false, "Read failed · retry"],
     ["acknowledged", true, "Configuration read"],
    ] as const) {
     const replies = driver.send({kind:"host_root_changed", root:"live",
      value:{configuration_request_result:{delivery,ok}}});
     expect(replies.some(effect => effect.kind === "machine_request")).toBe(false);
     const updated = frame(replies).nodes;
     expect(updated.find(node => node.id === read?.id)?.interaction.enabled).toBe(delivery !== "pending");
     const status = updated.find(node => node.text === text);
     expect(status?.clip.height ?? 0).toBeGreaterThan(0);
     expect(status?.clip.width ?? 0).toBeGreaterThan(0);
    }
    driver.send({kind:"host_root_changed",root:"live",value:{}});
   }
   if (family==="printer" && width===800 && height===480) {
    const equipment = frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,
     interface_profile:{...profile,heated_bed:true,fan:false}}})).nodes;
    for (const [id,label] of [["n6","Configuration read"],["n13.label","Extruder"],["n14.label","Heated bed"]]) {
     const node = equipment.find(item=>item.id===id);
     expect(node?.text).toBe(label);
     expect(node?.clip.height ?? 0).toBeGreaterThan(0);
     expect(node?.clip.width ?? 0).toBeGreaterThan(0);
    }
   }
   for (const update of [{...profile, status: "unknown" as const},
    {...profile, printer: false, extruder: false, fan: false}]) {
    const next = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, interface_profile: update}});
    expect(next.some(e => e.kind === "machine_request")).toBe(false);
    expect(frame(next).nodes.some(n => n.id === "detected_group")).toBe(false);
   }
  } finally {
   driver.runtime.dispose();
  }
 }
});
