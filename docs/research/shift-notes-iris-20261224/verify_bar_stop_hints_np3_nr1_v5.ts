import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/plotter/home.yaml","examples/interface-sets/plotter/pen.yaml","examples/interface-sets/printer/home.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
for(const [family,page] of [["plotter","home"],["plotter","pen"],["printer","home"]] as const)for(const [width,height,shape] of [[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"],[256,256,"round"],[300,300,"round"],[256,144,"rect"],[800,480,"rect"]] as const){
let d:Driver|undefined;
try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d;const reading={value:12,unit:"mm",validity:"known",observed_at:1000};
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Run",timestamp:1000,capabilities:{"job.cancel":true,"job.stop":true,stop:true,"job.pause":true},axes:{x:reading,y:{...reading,value:34}},machine_axes:{x:reading,y:{...reading,value:34}},work_axes:{x:reading,y:{...reading,value:34}},configured_axes:{X:"x",Y:"y"},work_offset:{...reading,value:2,unit:""},outputs:{},temperatures:{},alarms:[],job:{state:"running",path:"/sd/fixture.nc"},interface_profile:{status:"ready",source:"fixture",cnc:false,printer:family==="printer",laser:false,plotter:family==="plotter",lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false}};
driver.send({kind:"machine_snapshot",snapshot:snap});
const path=page+".yaml";const r=driver.send({kind:"start",interface_id:family,entry_screen:path}).find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content")throw Error("no read");
const e=driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL("examples/interface-sets/"+family+"/"+path,root)).bytes()});
let v=frame(e);const stop=v.nodes.find(x=>x.kind==="button"&&/^Stop/.test(x.text??"")&&x.interaction.enabled);const focus=stop?driver.send({kind:"input",event:{kind:"focus",node_id:stop.id,source:"button",timestamp:driver.now+1,repeat:false}}):[];if(stop)v=frame(focus);const external=[...e,...focus].filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind));
const nodes=v.nodes.filter(x=>x.text||x.a11y.label||x.decoration).map(x=>({id:x.id,text:x.text,label:x.a11y.label,kind:x.kind,font_size:x.font_size,interaction:x.interaction,bounds:x.bounds,clip:x.clip,label_box:x.label_box,icon_box:x.icon_box,text_rotation:x.text_rotation,decoration:x.decoration,draw:x.draw}));
const focusedChecks=[];if(shape==="round"&&width<320){for(const n of v.nodes.filter(x=>x.kind==="button"&&x.interaction.enabled)){const changes=driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}});external.push(...changes.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)));const q=frame(changes),f=q.nodes.find(x=>x.id===n.id);focusedChecks.push({id:n.id,text:n.text,focus:q.focus_id,bounds:f?.bounds,clip:f?.clip});}}records.push({family,page,width,height,shape,nodes,external,focusedChecks});
}catch(e){errors.push({family,page,width,height,shape,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Native frame geometry only: plotter Home/Pen and printer Home, short/wide/round viewports, two-button control hints, known XY without Z/A; no activation",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
