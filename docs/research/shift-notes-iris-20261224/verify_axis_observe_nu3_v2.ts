import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal/axis-info.yaml","examples/shared-screens/machine-v1/information/observe-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"],[480,480,"rect"]] as const;
for(const [width,height,shape] of sizes)for(const mode of ["unknown","mixed","explicit-unknown","custom-mixed"]){
let d:Driver|undefined;
try {
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d;let external:unknown[]=[];const local=(e:readonly CoreEffect[])=>{external.push(...e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)));return e};
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const axes=mode==="custom-mixed"?{axis_x:m,axis_y:{...m,value:23},axis_z:{...m,value:34},axis_a:{...m,value:45}}:{x:m,y:{...m,value:23},z:{...m,value:34},a:{...m,value:45}};
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes,machine_axes:axes,work_axes:axes,configured_axes:mode==="custom-mixed"?{X:"axis_x",Y:"axis_y",Z:"axis_z",A:"axis_a"}:{X:"x",Y:"y",Z:"z",A:"a"},homed:mode==="mixed"?{x:"known_homed",y:"known_unhomed",z:"unknown"}:mode==="custom-mixed"?{axis_x:"known_homed",axis_y:"known_unhomed",axis_z:"unknown"}:mode==="explicit-unknown"?{x:"unknown",y:"unknown",z:"unknown",a:"unknown"}:undefined,outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:{status:"ready",source:"fixture",cnc:true,printer:false,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false}};
driver.send({kind:"machine_snapshot",snapshot:snap});
async function arrive(e:readonly CoreEffect[],expected:string){const r=local(e).find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"||r.path!==expected)throw Error("expected "+expected+" "+JSON.stringify(r));const file=r.path.startsWith("shared/")?"examples/shared-screens/"+r.path.slice(7):"examples/interface-sets/universal/"+r.path;return frame(local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL(file,root)).bytes()})))}
function detail(v:RenderFrame){return v.nodes.filter(x=>x.text||x.a11y.label).map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}));}
const page=await arrive(driver.send({kind:"start",interface_id:"universal",entry_screen:"axis-info.yaml"}),"axis-info.yaml");
const choices=page.nodes.filter(x=>x.kind==="button"&&x.interaction.enabled&&/^[XYZA]$/.test(x.text??""));const dests=[];
for(const n of choices) {const f=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}})));if(f.focus_id!==n.id)throw Error("focus "+n.text);const q=await arrive(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}),"shared/machine-v1/information/observe-axis.yaml");const ret=frame(local(driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}})));if(ret.focus_id!==n.id)throw Error("Back "+n.text);dests.push({axis:n.text,label:n.a11y.label,nodes:detail(q)});}
records.push({width,height,shape,mode,page:detail(page),dests,external});
}catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Current native universal axis observations and four passive per-axis detail routes, unknown/mixed homing; no movement.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
