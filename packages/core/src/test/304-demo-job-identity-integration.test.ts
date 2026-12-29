// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

/** Enter a saved printer demo screen without invoking a machine or changing host settings. */
async function open_job(driver: Driver, path: string): Promise<RenderFrame> {
 const read = driver.send({kind:"navigate", target:path, mode:"push"}).find(effect => effect.kind === "read_content");
 if (!read) throw new Error("Missing demo route " + path);
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + path, import.meta.url)).bytes();
 const effects = driver.send({kind:"content_loaded", path, key:read.key, bytes});
 expect(effects.filter(effect => ["machine_request","setting_write","plugin_request"].includes(effect.kind))).toEqual([]);
 return frame(effects);
}

for (const [width, height, shape] of [
 [800,480,"rect"], [1100,420,"rect"], [1800,600,"rect"], [1800,900,"rect"], [3000,1200,"rect"],
 [640,480,"rect"], [300,240,"rect"], [360,360,"round"], [640,172,"rect"], [240,240,"round"],
] as const) {
 const viewport = {...config().viewport,width,height,shape};
 const primary = ["standard-17","wide-28","compact-16"];
 for (const phase of ["idle","paused","running","unknown"] as const) {
  it(`identifies the ${phase} demo job at ${width} × ${height} without borrowing a selection`, async () => {
   const driver = new Driver({registry:COMPONENT_REGISTRY,viewport});
   try {
    driver.load(screen("origin", [], {session_defaults:{
     demo_print:phase, chosen_filename:"Calibration cube", filename:phase === "running" ? "Benchy" : "",
     progress:phase === "running" ? 0 : 101,
    }}));
    const paused = await open_job(driver, "paused.yaml");
    const summary = paused.nodes.find(node => ["standard-14","wide-25","compact-14"].includes(node.id));
    expect(summary?.text).toBe({
     idle:"No paused print", running:"Print running", unknown:"Print state unknown",
     paused:"File name unavailable · Progress unavailable",
    }[phase]);
    expect(paused.nodes.find(node => primary.includes(node.id))?.interaction.enabled).toBe(phase === "paused");
    const stop = await open_job(driver, "stop-confirm.yaml");
    const target = stop.nodes.find(node => ["standard-14","wide-25","compact-14"].includes(node.id));
    expect(target?.text).toBe({
     idle:"No active demo print", running:"Running · Benchy · 0 %", unknown:"Print state unknown",
     paused:"Paused · File name unavailable · Progress unavailable",
    }[phase]);
    expect(stop.nodes.find(node => primary.includes(node.id))?.interaction.enabled)
     .toBe(phase === "paused" || phase === "running");
   } finally { driver.runtime.dispose(); }
  });
 }

 for (const chosen_filename of ["Bracket","Benchy"]) {
  it(`reviews ${chosen_filename} after completing Benchy at ${width} × ${height}`, async () => {
   const driver = new Driver({registry:COMPONENT_REGISTRY,viewport});
   try {
    driver.load(screen("origin", [], {session_defaults:{filename:"Benchy", chosen_filename}}));
    const complete = await open_job(driver, "complete.yaml");
    expect(complete.nodes.some(node => node.text === "Benchy · Progress unavailable")).toBe(true);
    const review = complete.nodes.find(node => primary.includes(node.id));
    expect(review?.text).toBe(chosen_filename === "Benchy" ? "Print again…" : "Review print…");
   } finally { driver.runtime.dispose(); }
  });
 }
}
