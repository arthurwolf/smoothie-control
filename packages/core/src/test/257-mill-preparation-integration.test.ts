// External
import {expect, it} from "bun:test";
// Ours
import {COMPONENT_REGISTRY} from "@smoothie-control/contracts";
import {config, Driver, frame, deliver_authored, request_controller_screen} from "./runtime_helpers";

const destinations = [
 ["mill_stock", "stock.yaml"],
 ["mill_feed_review", "shared/machine-v1/overrides/without-extruder/override-overview.yaml"],
] as const;
const profile = (status: "unknown" | "loading" | "ready" | "error") => ({
 status, source:"fixture", printer:false, cnc:true, laser:false, plotter:false, lathe:false,
 extruder:false, heated_bed:false, spindle:false, probe:false, fan:false,
 hotend_output:"", bed_output:"", fan_output:"", spindle_output:"",
 hotend_unit:"", bed_unit:"", fan_unit:"", spindle_unit:"", tool_count:0, unmapped_count:0,
});
for (const [width, height, shape] of [
 [800, 480, "rect"], [640, 172, "rect"], [320, 240, "rect"], [480, 320, "rect"],
 [300, 180, "rect"], [240, 135, "rect"], [240, 240, "round"], [360, 360, "round"],
] as const) {
 it(`should review mill setup without commanding the controller at ${width} × ${height} ${shape}`, async () => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls:"two_button",
   viewport:{...config().viewport, width, height, shape}});
  try {
   driver.send({kind:"machine_snapshot", snapshot:{session_id:1, connection_state:"connected",
    machine_state:"Idle", timestamp:1, capabilities:{}, axes:{}, alarms:[], outputs:{},
    temperatures:{}, job:{state:"idle"}}});
   const start = request_controller_screen(driver, "cnc", "milling-preflight.yaml");
   const menu = frame(await deliver_authored(driver, start));
   const status_text = (view: ReturnType<typeof frame>) => view.nodes.map(node => node.text).filter((text): text is string => !!text);
   expect(status_text(menu)).toContain("Machine type not detected");
   expect(menu.nodes.some(node => node.id === "prepare-detect" && node.clip.height > 0)).toBe(true);
   for (const [status, message] of [["loading", "Reading configuration…"], ["error", "Cannot read configuration"], ["unknown", "Machine type not detected"]] as const) {
    const updated = frame(driver.send({kind:"machine_snapshot", snapshot:{
     session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:driver.now+1,capabilities:{},axes:{},alarms:[],outputs:{},
     temperatures:{},job:{state:"idle"},interface_profile:profile(status),
    }}));
    expect(status_text(updated)).toContain(message);
    expect(updated.nodes.some(node => node.id === "prepare-detect" && node.clip.height > 0)).toBe(true);
   }
   const ready = frame(driver.send({kind:"machine_snapshot", snapshot:{
    session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:driver.now+1,capabilities:{},axes:{},alarms:[],outputs:{},
    temperatures:{},job:{state:"idle"},interface_profile:profile("ready"),
   }}));
   expect(status_text(ready)).not.toContain("Machine type not detected");
   expect(ready.nodes.some(node => node.id === "prepare-detect" && node.clip.height > 0)).toBe(false);
   for (const [node_id, path] of destinations) {
    const focus = driver.send({kind:"input", event:{kind:"focus", node_id, source:"button", timestamp:driver.now+1, repeat:false}});
    expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
    const button = frame(focus).nodes.find(n => n.id === node_id);
    if (!button) throw Error("Missing preparation action " + node_id);
    expect(button.clip).toEqual(button.bounds);
    const x = button.bounds.x + button.bounds.width / 2;
    const y = button.bounds.y + button.bounds.height / 2;
    const events = (["pointer_down","pointer_up"] as const).flatMap(kind => driver.send({
     kind:"input", event:{kind, id:1, x, y, source:"touch", timestamp:driver.now+1, repeat:false},
    }));
    const read = events.find(e => e.kind === "read_content");
    if (!read) throw Error("Missing route for " + node_id);
    expect(read.path).toBe(path);
    const loaded = await deliver_authored(driver, read);
    if (node_id === "mill_feed_review") {
     const blocked = frame(loaded).nodes;
     expect(blocked.find(n => n.id === "override-blocked.message")?.text).toBe("Not available on this controller");
     expect(blocked.some(n => n.id === "override-blocked.close")).toBe(false);
    }
    const back = driver.send({kind:"input", event:{kind:"back", timestamp:driver.now+1, source:"button", repeat:false}});
    expect(frame(back).screen_instance_id).toBe(menu.screen_instance_id);
    expect([...focus,...events,...loaded,...back].some(e => e.kind === "machine_request")).toBe(false);
   }
  } finally { driver.runtime.dispose(); }
 });
}
