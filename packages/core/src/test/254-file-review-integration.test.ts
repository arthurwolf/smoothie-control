// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const viewports = [
 [320, 240, "rect"], [480, 200, "rect"], [800, 480, "rect"], [360, 360, "round"],
 [300, 240, "rect"], [320, 140, "rect"], [640, 172, "rect"],
] as const;

it.each(viewports)("lathe retains the rename draft and keeps a second Delete tap outside confirmation at %i × %i %s", async (width, height, shape) => {
 const family = "lathe";
 const path = "/sd/part.nc";
 const destination = "/sd/tool rack.nc";
 const wide = width >= 700;
 const viewport = { ...config().viewport, width, height, shape };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
 const key = () => ({ source: "keyboard" as const, repeat: false, timestamp: driver.now + 1 });
 /** Review must not emit a controller request. */
 function safe(effects: readonly CoreEffect[]): readonly CoreEffect[] {
  expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
  return effects;
 }
 /** Use the panel focus controls, including scroll reveal. */
 function press(node_id: string): readonly CoreEffect[] {
  safe(driver.send({kind:"input",event:{kind:"focus",node_id,...key()}}));
  return safe(driver.send({kind:"input",event:{kind:"activate",...key()}}));
 }
 /** Measure the visible target rather than its unclipped layout rectangle. */
 function center(_view: RenderFrame, id: string) {
  const revealed = frame(safe(driver.send({kind:"input",event:{kind:"focus",node_id:id,...key()}})));
  const button = revealed.nodes.find(n => n.id === id);
  if (!button?.interaction.enabled || !button.clip.height) throw Error("Missing button " + id);
  expect(button.clip).toEqual(button.bounds);
  return {x:button.clip.x + button.clip.width / 2, y:button.clip.y + button.clip.height / 2};
 }
 try {
  driver.send({kind:"machine_snapshot",snapshot:{
   session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,job:{state:"unknown"},
   capabilities:{"job.list":true,"job.select":true,"job.move":true,"job.delete":true},
   axes:{},outputs:{},temperatures:{},alarms:[],job_listing:{entries:[{kind:"unknown",selectable:true,path}],complete:true},
  }});
  await deliver_authored(driver,request_controller_screen(driver,family,"jobs.yaml"));
  safe(driver.send({kind:"input",event:{kind:"select_item",node_id:"controller_files",item_key:path,...key()}}));
  const read = press("file_manage").find(e => e.kind === "read_content");
  if (!read) throw Error("Missing file actions");
  const opened = frame(await deliver_authored(driver,read));
  expect(opened.nodes.find(n => n.id === "edit_source")?.text).toBe(path);
  if (family === "lathe") expect(opened.nodes.some(n => n.text === "Source")).toBe(true);
  expect(opened.nodes.find(n => n.id === "file_not_selected")?.clip.height ?? 0).toBe(0);
  const missing_move = frame(safe(driver.send({kind:"machine_snapshot",snapshot:{
   session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1001,job:{state:"unknown"},
   capabilities:{"job.list":true,"job.select":true,"job.move":false,"job.delete":true},
   axes:{},outputs:{},temperatures:{},alarms:[],job_listing:{entries:[{kind:"unknown",selectable:true,path}],complete:true},
  }})));
  expect(missing_move.nodes.some(n => n.text?.includes("file move support"))).toBe(true);
  expect(missing_move.nodes.find(n => n.id === "edit_move")?.interaction.enabled).toBe(false);
  expect(missing_move.nodes.find(n => n.id === "edit_delete")?.interaction.enabled).toBe(true);
  const running = frame(safe(driver.send({kind:"machine_snapshot",snapshot:{
   session_id:1,connection_state:"connected",machine_state:"Running",timestamp:1002,job:{state:"running",path:"/sd/active.nc"},
   capabilities:{"job.list":true,"job.select":true,"job.move":true,"job.delete":true},
   axes:{},outputs:{},temperatures:{},alarms:[],job_listing:{entries:[{kind:"unknown",selectable:true,path}],complete:true},
  }})));
  expect(running.nodes.some(n => n.text?.includes("Machine must be Idle."))).toBe(true);
  safe(driver.send({kind:"machine_snapshot",snapshot:{
   session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1002,job:{state:"unknown"},
   capabilities:{"job.list":true,"job.select":true,"job.move":true,"job.delete":true},
   axes:{},outputs:{},temperatures:{},alarms:[],job_listing:{entries:[{kind:"unknown",selectable:true,path}],complete:true},
  }}));
  const point = center(opened,"edit_delete");
  const tap = () => (["pointer_down","pointer_up"] as const).flatMap(kind => safe(driver.send({
   kind:"input",event:{kind,id:1,...point,source:"touch",repeat:false,timestamp:driver.now+1},
  })));
  const review = frame(tap().reverse());
  center(review,"confirm_delete");
  const second = tap();
  if (!second.some(e => e.kind === "render" && e.frame.nodes.some(n => n.id === "edit_move"))) press("cancel_edit");
  const editing = frame(press("edit_move"));
  center(editing,"cancel_edit");
  expect(editing.nodes.find(n => n.id === "move_destination_group")?.clip.height).toBeGreaterThan(0);
  expect(editing.nodes.find(n => n.id === "destination")?.clip.height).toBeGreaterThan(0);
  safe(driver.send({kind:"input",event:{kind:"focus",node_id:"destination",...key()}}));
  safe(driver.send({kind:"input",event:{kind:"text",text:"",edit_mode:"replace",...key()}}));
  const blank = frame(safe(driver.send({kind:"input",event:{kind:"key",key:"Enter",pressed:true,modifiers:[],...key()}})));
  expect(blank.nodes.some(n => n.text?.includes("Enter a destination path."))).toBe(true);
  expect(blank.nodes.find(n => n.id === "review_move")?.interaction.enabled).toBe(false);
  safe(driver.send({kind:"input",event:{kind:"focus",node_id:"destination",...key()}}));
  safe(driver.send({kind:"input",event:{kind:"text",text:destination,edit_mode:"replace",...key()}}));
  safe(driver.send({kind:"input",event:{kind:"key",key:"Enter",pressed:true,modifiers:[],...key()}}));
  const resized = frame(safe(driver.send({kind:"viewport_changed",viewport:{...viewport,width:wide?1280:800,height:wide?800:480}})));
  expect(resized.nodes.find(n => n.id === "move_destination_group")?.clip.height).toBeGreaterThan(0);
  expect(resized.nodes.find(n => n.id === "destination")?.clip.height).toBeGreaterThan(0);
  expect(resized.nodes.find(n => n.id === "destination")?.value).toBe(destination);
  const confirm = frame(press("review_move"));
  expect(confirm.nodes.some(n => n.text?.includes(destination))).toBe(true);
  expect(frame(press("cancel_edit")).nodes.find(n => n.id === "edit_source")?.text).toBe(path);
 } finally { driver.runtime.dispose(); }
});

it.each(viewports)("shows a real empty state when Lathe file actions open without a selected file at %i × %i %s", async (width, height, shape) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape},controls:"two_button"});
 try {
  driver.send({kind:"machine_snapshot",snapshot:{
   session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,job:{state:"unknown"},
   capabilities:{"job.list":true,"job.select":true,"job.move":true,"job.delete":true},
   axes:{},outputs:{},temperatures:{},alarms:[],job_listing:{entries:[],complete:true},
  }});
  const request=request_controller_screen(driver,"lathe","file-actions.yaml");
  const opened=frame(await deliver_authored(driver,request));
  expect(opened.nodes.some(n => n.id === "file_not_selected" && n.clip.height > 0)).toBe(true);
  expect(opened.nodes.some(n => n.id === "edit_move" && n.clip.height > 0)).toBe(false);
  expect(opened.nodes.some(n => n.id === "edit_delete" && n.clip.height > 0)).toBe(false);
 } finally { driver.runtime.dispose(); }
});
