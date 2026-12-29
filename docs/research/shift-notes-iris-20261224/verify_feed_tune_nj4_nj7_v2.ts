import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/cnc/job.yaml","examples/interface-sets/cnc/tune.yaml","examples/shared-screens/machine-v1/common/tune.yaml","examples/shared-screens/machine-v1/overrides/without-extruder/override-adjust.yaml","examples/shared-screens/machine-v1/overrides/without-extruder/override-presets.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"],[480,480,"rect"]] as const;
for(const [width,height,shape] of sizes)for(const reading of ["known","stale","missing","wrong-unit","negative","too-high"]){
let d:Driver|undefined;
try{
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d;let external:unknown[]=[];
function local(e:readonly CoreEffect[]){external.push(...e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)));return e}
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Run",timestamp:1000,capabilities:{"override.feed":true},axes:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"running",path:"/sd/fixture.nc"},overrides:reading==="missing"?{}:{feed:{value:reading==="negative"?-1:reading==="too-high"?10001:70,unit:reading==="wrong-unit"?"mm":"percent",validity:reading==="stale"?"stale":"known",observed_at:1000}},interface_profile:{status:"ready",source:"fixture",cnc:true,printer:false,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false}};
driver.send({kind:"machine_snapshot",snapshot:snap});
async function arrive(e:readonly CoreEffect[],expected?:string):Promise<RenderFrame>{let next=local(e);for(let i=0;i<3;i++){const r=next.find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"){if(expected&&driver.runtime.get_snapshot().screen_path!==expected)throw Error("expected "+expected+" got "+driver.runtime.get_snapshot().screen_path);return frame(next)}const file=r.path.startsWith("shared/")?"examples/shared-screens/"+r.path.slice(7):"examples/interface-sets/cnc/"+r.path;next=local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL(file,root)).bytes()}))}throw Error("alias depth")}
function detail(v:RenderFrame){return v.nodes.filter(x=>x.text||x.a11y.label||x.kind==="number_input").map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}));}
function press(v:RenderFrame,label:string){const n=v.nodes.find(x=>x.kind==="button"&&x.interaction.enabled&&(x.text===label||x.a11y.label===label));if(!n)throw Error("missing "+label+" "+JSON.stringify(detail(v).filter(x=>x.kind==="button").map(x=>[x.text,x.label,x.enabled])));const f=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}})));if(f.focus_id!==n.id)throw Error("focus "+label);return local(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}))}
const job=await arrive(driver.send({kind:"start",interface_id:"cnc",entry_screen:"job.yaml"}),"job.yaml");
const tune=await arrive(press(job,"Tune"),"shared/machine-v1/common/tune.yaml");
const edit=await arrive(press(tune,"Adjust feed %"),"shared/machine-v1/overrides/without-extruder/override-adjust.yaml");
const field=edit.nodes.find(x=>x.id==="operator_feed_percent");
const back=frame(local(driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}})));
const presets=await arrive(press(back,"Feed presets"),"shared/machine-v1/overrides/without-extruder/override-presets.yaml");
records.push({width,height,shape,reading,tune:detail(tune),edit:detail(edit),presets:detail(presets),field:field?{id:field.id,kind:field.kind,text:field.text,label:field.a11y.label,enabled:field.interaction.enabled,bounds:field.bounds,clip:field.clip,interaction:field.interaction}:null,external});
}catch(e){errors.push({width,height,shape,reading,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Current CNC Job→Tune→Adjust feed→Back→Feed presets, actual native WASM with synthetic reported override and no mutation.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
