import {describe,it,expect} from "bun:test";
import {render_nodes} from "./components_helpers.ts";
import {COMPONENT_REGISTRY} from "@smoothie-control/contracts";
import {config, Driver, frame, screen} from "./runtime_helpers.ts";

const authored = async (path: string, id: string) => {
 const source = await Bun.file(new URL("../../../../" + path, import.meta.url)).text();
 const document = Bun.YAML.parse(source) as {root: unknown, variants?: {root: unknown}[]};
 function find(value: unknown): Record<string, unknown> | undefined {
  if (!value || typeof value !== "object") return;
  const node = value as Record<string, unknown>;
  if (node.id === id && node.kind === "slider") return node;
  for (const child of Object.values(node)) {
   const result = find(child);
   if (result) return result;
  }
 }
 const slider = find(document);
 if (!slider) throw Error("Missing range " + id + " in " + path);
 return slider;
};

const displays = [[480,480], [800,480], [360,360], [640,172], [172,640]] as const;
function panel(width: number, height: number) {
 return new Driver({registry: COMPONENT_REGISTRY, viewport: {
  ...config().viewport, width, height, shape: width === 360 ? "round" : "rect",
  orientation: width < height ? "portrait" : "landscape",
 }});
}

describe("Operator adjustment controls", () => {
 it("keeps both demo fan shortcuts visible and changes only the simulated fan", async () => {
  const bytes = await Bun.file(new URL("../../../../demos/3d-printer/fan.yaml", import.meta.url)).bytes();
  for (const [width, height] of [[320,240], [360,360], [172,640]] as const) {
   const driver = panel(width, height);
   try {
    const read = driver.send({kind:"start", interface_id:"fixture", entry_screen:"fan.yaml"})
     .find(effect => effect.kind === "read_content");
    if (read?.kind !== "read_content") throw Error("Missing fan screen request");
    const initial = frame(driver.send({kind:"content_loaded", key:read.key, path:read.path, bytes}));
    const off = initial.nodes.find(n => n.id === "compact-15");
    const full = initial.nodes.find(n => n.id === "compact-16");
    if (!off || !full) throw Error("Missing demo shortcuts");
    expect(off.bounds.width).toBeCloseTo(full.bounds.width, 1);
    if (width === 172) {
     expect(full.bounds.y).toBeGreaterThan(off.bounds.y + off.bounds.height);
    } else {
     expect(full.bounds.y).toBe(off.bounds.y);
     expect(full.bounds.x).toBeGreaterThan(off.bounds.x + off.bounds.width);
    }
    for (const [button, expected] of [[off, 0], [full, 100]] as const) {
     expect(button.clip).toEqual(button.bounds);
     expect(button.bounds.height).toBeGreaterThanOrEqual(44);
     driver.send({kind:"input",event:{kind:"focus",node_id:button.id,source:"platform",timestamp:driver.now+1,repeat:false}});
     const effects = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
     expect(effects.filter(e => e.kind === "setting_write" || e.kind === "machine_request")).toEqual([]);
     const reading = frame(effects).nodes.find(n => n.id === "demo_adjust_fan_reading");
     expect(reading?.text?.replace(/\s/g,"")).toBe(expected + "%");
    }
   } finally {
    driver.runtime.dispose();
   }
  }
 });
 it("preserves numeric strings in the Pi controller and travel drafts", async () => {
  const saved = Object.fromEntries([..."xyzabc"].flatMap(axis => [
   [axis + "_min", "-12.500"], [axis + "_max", "155.25"], [axis + "_feed", "1500"],
  ]));
  for (const path of ["controller-profile.yaml", "pi-travel.yaml"]) {
   const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/" + path, import.meta.url)).bytes();
   const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities:{target_pi:true},
    viewport:{...config().viewport, width:800, height:480}});
   try {
    const request = driver.send({kind:"start", interface_id:"fixture", entry_screen:path})
     .find(e => e.kind === "read_content");
    if (request?.kind !== "read_content") throw Error("Missing panel request");
    driver.send({kind:"content_loaded", path, key:request.key, bytes});
    let view = frame(driver.send({kind:"host_root_changed", root:"live", value:{
     controller_profile:{baud:"115200", endpoint:"/dev/fixture"},
     pi_travel:{revision:"12", writable:true, x:true, y:true, z:true, a:true, b:true, c:true, saved},
    }}));
    if (path === "pi-travel.yaml") {
     driver.send({kind:"input", event:{kind:"focus", node_id:"pi_travel_edit", source:"platform", repeat:false, timestamp:driver.now+1}});
     const effects = driver.send({kind:"input", event:{kind:"activate", source:"button", repeat:false, timestamp:driver.now+1}});
     expect(effects.filter(e => e.kind === "setting_write" || e.kind === "machine_request")).toEqual([]);
     view = frame(effects);
    }
    for (const [id, text] of Object.entries(path === "pi-travel.yaml" ? saved : {profile_baud:"115200"})) {
     const node = view.nodes.find(n => n.id === id)!;
     expect(node.kind).toBe("text_input");
     expect(node.text).toBe(text);
     expect(node.text_align).toBe("center");
     expect(node.style.text_role).toBe("section");
    }
   } finally {
    driver.runtime.dispose();
   }
  }
 });
 it("keeps the signed Flow steps in sync with the centred draft without applying it", async () => {
  const bytes = await Bun.file(new URL(
   "../../../../examples/shared-screens/machine-v1/overrides/with-extruder/override-adjust.yaml", import.meta.url,
  )).bytes();
  for (const [width, height] of displays) {
   const driver = panel(width, height);
   try {
    driver.load(screen("caller", [{kind:"button", id:"open", text:"Open", events:{
     activate:[{kind:"navigate", mode:"push", target:"override-adjust.yaml", arguments:{override:"flow"}}],
    }}]));
    driver.send({kind:"machine_snapshot", snapshot:{
     session_id:1, connection_state:"connected", machine_state:"Idle", timestamp:1,
     axes:{}, outputs:{}, temperatures:{}, job:{state:"idle"}, alarms:[],
     capabilities:{override:true, "override.flow":true},
     interface_profile:{status:"ready", source:"fixture", printer:true, extruder:true, fan:false,
      cnc:false, laser:false, plotter:false, lathe:false, heated_bed:false, spindle:false, probe:false,
      hotend_output:"hotend", bed_output:"", spindle_output:"", fan_output:"",
      hotend_unit:"celsius", bed_unit:"", fan_unit:"", spindle_unit:"", tool_count:1, unmapped_count:0},
    }});
    const activate = (id: string) => {
     driver.send({kind:"input", event:{kind:"focus", node_id:id, source:"platform", repeat:false, timestamp:driver.now+1}});
     const effects = driver.send({kind:"input", event:{kind:"activate", source:"button", repeat:false, timestamp:driver.now+1}});
     expect(effects.filter(e => e.kind === "diagnostic" || e.kind === "machine_request")).toEqual([]);
     return effects;
    };
    const read = activate("open").find(e => e.kind === "read_content");
    if (read?.kind !== "read_content") throw Error("Missing Flow request");
    let view = frame(driver.send({kind:"content_loaded", key:read.key, path:read.path, bytes}));
    const value = () => view.nodes.find(n => n.id === "operator_flow_percent")!;
    expect(value().text).toBe("100");
    expect(view.nodes.find(n => n.id === "override-now-next.value")?.text).toBe("No reading");
    expect(view.nodes.find(n => n.id === "override-draft-label.text")?.text).toBe("Start at 100%");
    for (const [id, sign, expected] of [["n11","−","95"], ["n17","+","100"], ["n17","+","105"], ["n11","−","100"]] as const) {
     const button = view.nodes.find(n => n.id === id)!;
     expect(button.text).toBe("5%");
     expect(button.icon_box).toBeDefined();
     expect(button.a11y.label.startsWith(sign)).toBe(true);
     view = frame(activate(id));
     expect(value().text).toBe(expected);
     expect(view.nodes.find(n => n.id === "override-draft-label.text")?.text).toBe("Draft %");
     expect(value().text_align).toBe("center");
    }
   } finally {
    driver.runtime.dispose();
   }
  }
 });
 for (const [path, id] of [
  ["examples/shared-screens/device-v1/responsive/display-settings.yaml", "brightness"],
  ["demos/3d-printer/display-settings.yaml", "brightness"],
  ["examples/shared-screens/gestures-v1/brightness.yaml", "brightness_value"],
 ] as const) {
  it("previews brightness beside the track and writes only on release in " + path, async () => {
   const bytes = await Bun.file(new URL("../../../../" + path, import.meta.url)).bytes();
   for (const [width, height] of displays) {
    const driver = panel(width, height);
    try {
     const read = driver.send({kind:"start", interface_id:"test", entry_screen:"panel.yaml"})
      .find(effect => effect.kind === "read_content");
     if (read?.kind !== "read_content") throw Error("Missing panel request");
     const view = frame(driver.send({kind:"content_loaded", key:read.key, path:read.path, bytes}));
     const slider = view.nodes.find(n => n.id === id)!;
     const display = view.nodes.find(n => n.id === id + "_reading")!;
     expect(display.text_align).toBe("center");
     expect(display.bounds.x).toBeGreaterThanOrEqual(slider.bounds.x + slider.bounds.width);
     // Hit the painted track, excluding the thumb padding at either end.
     const track = slider.draw?.find(p => p.kind === "line");
     if (track?.kind !== "line") throw Error("Missing brightness track");
     const [start, end] = track.points;
     if (!start || !end) throw Error("Incomplete brightness track");
     for (const [kind, percent] of [["pointer_down",5], ["pointer_move",65],
      ["pointer_move",100], ["pointer_up",100]] as const) {
      const effects = driver.send({kind:"input", event:{kind, id:1, source:"pointer",
       timestamp:driver.now+1, repeat:false, y:slider.bounds.y + start.y,
       x:slider.bounds.x + start.x + (end.x - start.x) * (percent - 5) / 95}});
      expect(effects.some(e => e.kind === "machine_request")).toBe(false);
      expect(effects.filter(e => e.kind === "setting_write")).toHaveLength(kind === "pointer_up" ? 1 : 0);
      expect(frame(effects).nodes.find(n => n.id === display.id)?.text).toBe(percent + " %");
     }
    } finally {
     driver.runtime.dispose();
    }
   }
  });
 }
 for (const [path, id, key, expected] of [
  ["demos/3d-printer/fan.yaml","demo_adjust_fan","session.fan",50],
  ["demos/3d-printer/speed-flow.yaml","range_demo_adjust_speed","session.speed",155],
  ["demos/3d-printer/speed-flow.yaml","range_demo_adjust_flow","session.flow",100],
  ["examples/interface-sets/universal/override-adjust.yaml","range_operator_feed_percent","session.operator_feed_percent",100],
  ["examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml","range_operator_fan_value","session.operator_fan_value",50],
  ["examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml","range_operator_spindle_normalized_value","session.operator_spindle_normalized_value",0.5],
  ["examples/shared-screens/device-v1/responsive/display-settings.yaml","brightness","settings.display.brightness",55],
  ["examples/shared-screens/gestures-v1/brightness.yaml","brightness_value","settings.display.brightness",55],
 ] as const) {
  it("should update " + key + " without issuing machine requests when dragging " + id, async () => {
   const slider = await authored(path,id);
   // Exercise the selected control without the surrounding profile and route guards.
   delete slider.visible_when;
   const result = render_nodes([slider,{kind:"text",id:"reading",text:"",bindings:{text:"text("+key+" ?? -1)"}}]);
   const bounds = result.frame.nodes.find(n=>n.id===id)!.bounds;
   const pointer = (kind:"pointer_down"|"pointer_move"|"pointer_up",fraction:number) => {
    const effects=result.driver.send({kind:"input",event:{kind,id:1,source:"pointer",timestamp:result.driver.now+1,repeat:false,
     x:bounds.x+bounds.width*fraction,y:bounds.y+bounds.height*0.7}});
    expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
    const writes=effects.filter(effect=>effect.kind==="setting_write");
    expect(writes.length).toBe(kind==="pointer_up" && key.startsWith("settings.") ? 1 : 0);
    return effects;
   };
   pointer("pointer_down",0.2);
   pointer("pointer_move",0.5);
   const released = frame(pointer("pointer_up",0.5));
   expect(Number(released.nodes.find(node=>node.id==="reading")?.text)).toBe(expected);
  });
 }
});
