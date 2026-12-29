import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/laser/home.yaml","examples/interface-sets/laser/job.yaml","examples/interface-sets/laser/laser-preflight.yaml","examples/interface-sets/laser/laser-setup.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
for(const [width,height,shape] of [[800,480,"rect"],[256,144,"rect"],[640,172,"rect"],[240,240,"round"]] as const)for(const machine_state of ["Door","Door:0","Idle"])for(const door of [undefined,"closed","open"] as const)for(const jobState of ["idle","running"] as const){
let d:Driver|undefined;
try{
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d;let external:unknown[]=[];
const local=(e:readonly CoreEffect[])=>{external.push(...e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)));return e};
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state,timestamp:1000,door,capabilities:{"job.pause":true,"job.resume":true},axes:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{},alarms:[],job:jobState==="running"?{state:"running",path:"/sd/fixture.nc"}:{state:"idle"},interface_profile:{status:"ready",source:"fixture",cnc:false,printer:false,laser:true,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false}};
driver.send({kind:"machine_snapshot",snapshot:snap});
async function arrive(e:readonly CoreEffect[],expected:string){const r=local(e).find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"||r.path!==expected)throw Error("expected "+expected+" "+JSON.stringify(r));return frame(local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL("examples/interface-sets/laser/"+r.path,root)).bytes()})))}
function detail(v:RenderFrame){return v.nodes.filter(x=>x.text||x.a11y.label).map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}));}
function press(v:RenderFrame,label:string){const n=v.nodes.find(x=>x.kind==="button"&&x.interaction.enabled&&(x.text===label||x.a11y.label===label));if(!n)throw Error("missing "+label);const f=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}})));if(f.focus_id!==n.id)throw Error("focus "+label);return local(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}))}
const home=await arrive(driver.send({kind:"start",interface_id:"laser",entry_screen:"home.yaml"}),"home.yaml");
const job=await arrive(driver.send({kind:"navigate",target:"job.yaml",mode:"push"}),"job.yaml");
records.push({width,height,shape,machine_state,door:door??"absent",jobState,home:detail(home),job:detail(job),external});
}catch(e){errors.push({width,height,shape,machine_state,door:door??"absent",jobState,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual current native laser Home→Job with independent synthetic Door state, enclosure sensor, and job state. No playback activated.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
