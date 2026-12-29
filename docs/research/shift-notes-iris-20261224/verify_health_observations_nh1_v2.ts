import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal/health-center.yaml","examples/shared-screens/machine-v1/diagnostics/health.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"],[480,480,"rect"]] as const;
for(const [width,height,shape] of sizes)for(const mode of ["known","unknown","partial","unmapped","stale"]){
let d:Driver|undefined;
try{
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d;let external:unknown[]=[];
const local=(e:readonly CoreEffect[])=>{external.push(...e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)));return e};
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:mode==="stale"?0:1000,capabilities:{"query.endstops":true},axes:{},machine_axes:{},work_axes:{},configured_axes:mode==="unmapped"?{}:{X:"x",Y:"y",Z:"z"},endstops:mode==="known"||mode==="stale"?{x:"open",y:"triggered",z:"open"}:mode==="partial"?{x:"triggered"}:undefined,probe:mode==="known"||mode==="stale"?"open":mode==="partial"?"triggered":undefined,outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:{status:"ready",source:"fixture",cnc:true,printer:false,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:mode!=="unmapped",fan:false}};
driver.send({kind:"machine_snapshot",snapshot:snap});
const path="shared/machine-v1/diagnostics/health.yaml";const r=local(driver.send({kind:"start",interface_id:"universal",entry_screen:path})).find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content")throw Error("no read");const v=frame(local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL(paths[1],root)).bytes()})));
const nodes=v.nodes.filter(x=>x.text||x.a11y.label).map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}));
const focuses=[];
for(const n of v.nodes.filter(x=>x.kind==="button"&&x.interaction.enabled)){const f=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}})));const m=f.nodes.find(x=>x.id===n.id);focuses.push({id:n.id,text:n.text,focus:f.focus_id,bounds:m?.bounds,clip:m?.clip})}
records.push({width,height,shape,mode,nodes,focuses,external});
}catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual native health screen passive synthetic commissioning observations, exact enabled focus geometry, no operations.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
