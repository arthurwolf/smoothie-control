// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

/** All edits on the printer demo must stay in the local session. */
function local(effects: readonly CoreEffect[]): readonly CoreEffect[] {
 expect(effects.filter(effect => ["machine_request","setting_write","plugin_request"].includes(effect.kind))).toEqual([]);
 return effects;
}

/** Use the route and arguments issued by the runtime. */
async function arrive(driver: Driver, effects: readonly CoreEffect[]): Promise<RenderFrame> {
 const read = local(effects).find(effect => effect.kind === "read_content");
 if (!read) return frame(effects);
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + read.path, import.meta.url)).bytes();
 return frame(local(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes})));
}

/** Focus by authored ID, including offscreen controls. */
function focus(driver: Driver, node_id: string): void {
 const effects = driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",timestamp:driver.now+1,repeat:false}});
 expect(frame(local(effects)).focus_id).toBe(node_id);
}

/** Follow a button's activation, including a cached Back transition. */
async function press(driver: Driver, id: string): Promise<RenderFrame> {
 focus(driver,id);
 return arrive(driver,driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));
}

for (const [width,height,shape] of [
 [800,480,"rect"],[1100,420,"rect"],[1800,600,"rect"],[1800,900,"rect"],[3000,1200,"rect"],
 [640,480,"rect"],[300,240,"rect"],[360,360,"round"],[640,172,"rect"],[240,240,"round"],
] as const) {
 for (const [demo_print,return_path] of [["running","history"],["paused","menu"],["idle","history"],["unknown","menu"]] as const) {
  it(`keeps ${demo_print} context independent of the ${return_path} route at ${width} × ${height}`, async () => {
   const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape}});
   try {
    driver.load(screen("origin",[{kind:"button",id:"open_tune",text:"Tune",events:{activate:[
     {kind:"navigate",target:"tune.yaml",mode:"push",arguments:{return_path}},
    ]}}],{session_defaults:{demo_print,speed:175,flow:86}}));
    focus(driver,"open_tune");
    const opening = local(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));
    expect(opening.find(effect => effect.kind === "read_content")).toMatchObject({
     path:"tune.yaml",screen_arguments:{return_path},
    });
    const menu = await arrive(driver,opening);
    const context = menu.nodes.filter(node => node.id === "n2" || node.id.startsWith("demo_notice"))
     .map(node => node.text).join(" ");
    expect(context.includes("Printing")).toBe(demo_print === "running");
    expect(context.includes("Paused")).toBe(demo_print === "paused");
    const [open,back,exit] = width >= 1100 ? ["wide-28","wide-32","wide-30"] as const :
     width >= 800 ? ["standard-17","standard-21","standard-19"] as const : ["compact-16","compact-18","compact-18"] as const;
    expect(menu.nodes.some(node => node.id === exit)).toBe(return_path === "history");
    const editor = await press(driver,open);
    expect(editor.nodes.find(node => node.id === "demo_adjust_speed")?.text).toBe("175");
    expect(editor.nodes.find(node => node.id === "demo_adjust_flow")?.text).toBe("86");
    expect(editor.nodes.filter(node => ["range_demo_adjust_speed","range_demo_adjust_flow"].includes(node.id)))
     .toHaveLength(shape === "round" && height < 300 ? 0 : 2);
    const restored = await press(driver,back);
    expect(restored.focus_id).toBe(open);
    if (return_path === "history") {
     await press(driver,exit);
     expect(driver.runtime.get_snapshot().screen_id).toBe("origin");
    }
   } finally { driver.runtime.dispose(); }
  });
 }
}

it("keeps the exact speed aligned with the next slider change without changing flow", async () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:800,height:480}});
 try {
  driver.load(screen("origin",[],{session_defaults:{flow:86}}));
  await arrive(driver,driver.send({kind:"navigate",target:"speed-flow.yaml",mode:"push"}));
  focus(driver,"demo_adjust_speed");
  local(driver.send({kind:"input",event:{kind:"text",edit_mode:"replace",text:"175",source:"keyboard",timestamp:driver.now+1,repeat:false}}));
  const committed = frame(local(driver.send({kind:"input",event:{kind:"activate",source:"keyboard",timestamp:driver.now+1,repeat:false}})));
  expect(committed.nodes.find(node => node.id === "demo_adjust_speed")?.text).toBe("175");
  const slider = committed.nodes.find(node => node.id === "range_demo_adjust_speed");
  if (!slider) throw new Error("Missing speed slider");
  const {x,y,width,height} = slider.bounds;
  for (const [kind,fraction] of [["pointer_down",0.2],["pointer_move",0.5],["pointer_up",0.5]] as const) {
   const effects = local(driver.send({kind:"input",event:{kind,id:1,source:"pointer",timestamp:driver.now+1,
    repeat:false,x:x+width*fraction,y:y+height*0.7}}));
   const view = frame(effects);
   if (fraction === 0.5) expect(view.nodes.find(node => node.id === "demo_adjust_speed")?.text).toBe("155");
   expect(view.nodes.find(node => node.id === "demo_adjust_flow")?.text).toBe("86");
  }
 } finally { driver.runtime.dispose(); }
});
