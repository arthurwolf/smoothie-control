import { chromium } from "/home/arthur/dev/smoothieware/smoothie-control/node_modules/.bun/playwright-core@1.64.0/node_modules/playwright-core/index.mjs";
import { createHash } from "node:crypto";
import { resolve, sep } from "node:path";

const [root, output] = Bun.argv.slice(2);
if (!root || !output) throw new Error("Expected dist, output directory and phase");
const observed: string[] = [];
const server = Bun.serve({
 websocket: {
  message(socket, message) {
   const text = String(message);
   observed.push(text);
   if (text.startsWith("get status")) socket.send("Idle|WPos:10,20,30,40\nok\n");
   else if (text.startsWith("M114")) socket.send("X:10 Y:20 Z:30 A:40\nok\n");
   else if (text.startsWith("M105")) socket.send("T:24 /0 B:22 /0\nok\n");
   else if (text.startsWith("$G")) socket.send("[GC:G21]\nok\n");
   else if (text.startsWith("cat ")) socket.send("ui.machine_type cnc\nspindle.enable true\nzprobe.enable true\n\x1a");
   else socket.send("ok\n");
  }
 },
 hostname: "127.0.0.1", port: 0,
 async fetch(request, server) {
  const { pathname } = new URL(request.url);
  if (pathname === "/command" && server.upgrade(request)) return undefined;
  const path = resolve(root, "." + (pathname === "/" ? "/scripts/interface-redesign-harness/index.html" : pathname));
  if (!path.startsWith(root + sep)) return new Response(null, { status: 400 });
  const file = Bun.file(path);
  return await file.exists() ? new Response(file) : new Response(null, { status: 404 });
 }
});
try {
 const browser = await chromium.launch({ executablePath: "/snap/bin/chromium", headless: true, args: ["--disable-dev-shm-usage"] });
 try {
  const page = await browser.newPage({ viewport: { width: 1600, height: 1050 } });
  page.setDefaultTimeout(15000);
  const errors: string[] = [];
  page.on("pageerror", error => errors.push(error.message));
  await page.goto(`http://127.0.0.1:${server.port}/`);
  await page.waitForFunction(() => Boolean(window.interface_qualification?.snapshot()));
  const open = page.getByRole("button", { name: "Open printer demo" });
  if (await open.count()) await open.first().click();
 const operating_profile={id:'synthetic-operating-fixture',family:'smoothieware',firmware_generation:'v2',transport:{kind:'websocket',url:`ws://127.0.0.1:${server.port}/command`},axis_map:{x:'X',y:'Y',z:'Z',a:'A'},units:{x:'mm',y:'mm',z:'mm',a:'degree',hotend:'celsius',bed:'celsius',fan:'pwm',spindle:'normalized'},output_map:[{id:'hotend',kind:'heater',unit:'celsius',min:0,max:300,write:{on_code:'M104',parameter:'S'}},{id:'bed',kind:'heater',unit:'celsius',min:0,max:120,write:{on_code:'M140',parameter:'S'}},{id:'fan',kind:'fan',unit:'pwm',min:0,max:255,write:{on_code:'M106',off_code:'M107',parameter:'S'}},{id:'spindle',kind:'spindle',unit:'normalized',min:0,max:1,write:{on_code:'M3',off_code:'M5',parameter:'S'}}],capabilities:{'protocol.grbl_mode':false,home:true,jog:true,set_output:true,override:true,'override.feed':true,'override.speed':true,'override.flow':true,'query.status':true,'query.position':true,'query.temperature':true,'query.modal_state':true}};
  const connected=await page.evaluate(profile=>window.interface_qualification.connect(profile),operating_profile);
  if (!connected?.ok) throw new Error(JSON.stringify(connected));
  await page.waitForFunction(() => {
   const machine=window.interface_qualification.snapshot()?.machine;
   return machine?.connection_state==='connected' && machine.interface_profile?.status==='ready' && machine.axes.a!=null;
  });
  const scene=page.locator(".runtime-scene");


  const sample = [
   ["cnc","prepare.yaml","144p"], ["cnc","jog-x.yaml","esp-round"], ["cnc","jog-z.yaml","panel-landscape"],
   ["laser","home.yaml","panel-portrait"], ["laser","setpoint-spindle.yaml","144p"],
   ["lathe","coordinate-systems.yaml","720p"], ["lathe","tool-1.yaml","esp-round"],
   ["marlin","filament.yaml","esp-round"], ["marlin","move-z-coarse.yaml","144p"],
   ["plotter","care-record.yaml","esp-round"], ["plotter","home.yaml","vga"],
   ["printer","media.yaml","esp-round"], ["printer","home.yaml","720p"],
   ["prusa","move-z-fine.yaml","panel-landscape"], ["prusa","override-presets.yaml","720p"],
   ["smoothie-glcd","bed.yaml","esp-round"], ["smoothie-glcd","adjust-speed.yaml","144p"],
   ["universal","settings.yaml","panel-landscape"], ["universal-large","home.yaml","720p"],
   ["universal-small","move-x-fine.yaml","144p"],
  ] as const;
  const manifest_file = Bun.file(output+"/screens.json");
  const manifest = await manifest_file.exists() ? await manifest_file.json() : [];
  for (const [index, [family,path,preset]] of sample.entries()) {
   if (manifest[index]?.family===family && manifest[index]?.path===path && manifest[index]?.preset===preset) continue;
   const selected = await page.evaluate(id=>window.interface_qualification.family(id),family);
   if (!selected.ok) throw Error(JSON.stringify(selected));
   await page.waitForFunction(()=>{const s=window.interface_qualification.snapshot();return s?.phase==="ready"&&s.runtime.interface_id===s.selected_interface_id&&s.runtime.pending_count===0;});
   const graph=await page.evaluate(()=>window.interface_qualification.graph());
   if (!graph.ok || !graph.value.nodes.some(node=>node.path===path)) throw Error(JSON.stringify({family,path,graph:graph.ok}));
   await page.evaluate(()=>window.interface_qualification.preview({printer:true,cnc:true,laser:true,plotter:true,lathe:true,extruder:true,heated_bed:true,spindle:true,probe:true,fan:true}));
   await page.getByLabel("Display size",{exact:true}).selectOption(preset);
   const result=await page.evaluate(({path,revision})=>window.interface_qualification.navigate(path,revision),{path,revision:graph.value.interface_id});
   if(!result.ok) throw Error(JSON.stringify(result));
   await page.waitForFunction(()=>window.interface_qualification.snapshot()?.runtime.pending_count===0);
   const frame=await page.evaluate(async()=>{
    await document.fonts.ready;
    await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
    const state=window.interface_qualification.snapshot();
    const frame=window.interface_qualification.frame();
    return {path:state?.runtime.screen_path,viewport:frame?.viewport,count:frame?.nodes.length,text:document.querySelector(".runtime-scene")?.textContent?.slice(0,160)};
   });
   if(!frame.count||!frame.viewport||!frame.path||!frame.text) throw Error(JSON.stringify({family,path,frame}));
   const id=String(index+1).padStart(2,"0");
   const image="images/"+id+".png";
   const bytes=await scene.screenshot({path:output+"/"+image,type:"png",scale:"css"});
   const width=bytes.readUInt32BE(16), height=bytes.readUInt32BE(20);
   const row={id,family,path,preset,image,width,height,frame,sha256:createHash("sha256").update(bytes).digest("hex")};
   manifest.push(row);
   await Bun.write(output+"/screens.json",JSON.stringify(manifest,null,2));
   console.log(JSON.stringify({type:"artifact",...row}));
  }
  if(errors.length) throw Error(JSON.stringify(errors));
 } finally { await browser.close(); }
} finally { server.stop(true); }
