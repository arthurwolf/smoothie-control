// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

/** These demo controls only update session state and navigate locally. */
function local(effects: readonly CoreEffect[]): readonly CoreEffect[] {
 expect(effects.filter(effect => ["machine_request","setting_write","plugin_request"].includes(effect.kind))).toEqual([]);
 return effects;
}

for (const [width,height,shape] of [
 [800,480,"rect"], [1100,420,"rect"], [1800,600,"rect"], [1800,900,"rect"], [3000,1200,"rect"],
 [640,480,"rect"], [300,240,"rect"], [360,360,"round"], [640,172,"rect"], [240,240,"round"],
] as const) {
 it(`keeps unreported and off targets distinct through preset selection at ${width} × ${height}`, async () => {
  const driver = new Driver({registry:COMPONENT_REGISTRY, viewport:{...config().viewport,width,height,shape}});
  /** Follow the screen request, including its authored return arguments. */
  async function arrive(effects: readonly CoreEffect[], path: string): Promise<RenderFrame> {
   const read = local(effects).find(effect => effect.kind === "read_content");
   if (read?.path !== path) throw new Error("Missing " + path);
   const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + path, import.meta.url)).bytes();
   return frame(local(driver.send({kind:"content_loaded",path,key:read.key,bytes})));
  }
  /** Use stable action IDs across the three button families. */
  function press(view: RenderFrame, ids: string[]): readonly CoreEffect[] {
   const node = view.nodes.find(item => ids.includes(item.id) && item.interaction.enabled);
   if (!node) throw new Error("No enabled " + ids.join("/"));
   local(driver.send({kind:"input",event:{kind:"focus",node_id:node.id,source:"button",timestamp:driver.now+1,repeat:false}}));
   return local(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));
  }
  try {
   driver.load(screen("origin", [], {session_defaults:{bed:0}}));
   const editor = await arrive(driver.send({kind:"navigate",target:"temperature.yaml",mode:"push"}),"temperature.yaml");
   expect(editor.nodes.find(node => node.id === "demo_adjust_nozzle")?.text).toBe("Unknown");
   expect(editor.nodes.find(node => node.id === "demo_adjust_bed")?.text).toBe("0");
   expect(editor.nodes.some(node => node.text?.includes("No target"))).toBe(true);
   let view = await arrive(press(editor,["standard-21","wide-32","compact-18"]),"preheat.yaml");
   expect(view.nodes.some(node => node.text?.includes("No target"))).toBe(true);
   expect(view.nodes.some(node => node.text === "Targets off")).toBe(false);
   for (const [ids,tag,nozzle,bed] of [
    [["standard-16","wide-27","compact-15"],"PLA targets",200,60],
    [["standard-17","wide-28","compact-16"],"PETG targets",235,80],
    [["standard-18","wide-29","compact-17"],"Targets off",0,0],
   ] as const) {
    view = frame(press(view,[...ids]));
    if (width >= 800 || (shape === "round" && height < 300)) {
     expect(view.nodes.some(node => node.text === tag)).toBe(true);
    }
    if (width >= 800) {
     expect(view.nodes.find(node => node.id === "nozzle_target.value")?.text).toBe(String(nozzle));
     expect(view.nodes.find(node => node.id === "bed_target.value")?.text).toBe(String(bed));
    } else {
     const readings = view.nodes.filter(node => ["binding-3836d74a7adfbfd8","n3","demo_bed_target"].includes(node.id))
      .map(node => node.text).join(" ");
     expect(readings).toContain("Nozzle " + nozzle + " °C");
     expect(readings).toContain("Bed " + bed + " °C");
    }
   }
   const returned = frame(press(view,["standard-19","wide-30","compact-18"]));
   expect(driver.runtime.get_snapshot().screen_path).toBe("temperature.yaml");
   for (const id of ["demo_adjust_nozzle","demo_adjust_bed"]) {
    expect(returned.nodes.find(node => node.id === id)?.text).toBe("0");
   }
  } finally { driver.runtime.dispose(); }
 });
}
