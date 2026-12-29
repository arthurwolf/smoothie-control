import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/laser/laser-focus.yaml","examples/interface-sets/laser/laser-preflight.yaml","examples/shared-screens/machine-v1/motion/zero-work-origin.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"],[480,480,"rect"]] as const;
for(const [width,height,shape] of sizes) for(const mode of ["mapped","not-mapped","not-reported","mapped-not-observed","legacy"]){
let d:Driver|undefined;
try {
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d;const known={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const axes=mode==="mapped"||mode==="legacy"?{x:known,y:known,z:known}:mode==="not-mapped"?{x:known,y:known,z:known}: {x:known,y:known};
const configured_axes=mode==="legacy"||mode==="not-reported"?undefined:mode==="not-mapped"?{X:"x",Y:"y"}:{X:"x",Y:"y",Z:"z"};
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true,work_offset:true},axes,machine_axes:axes,work_axes:axes,configured_axes,work_offset:{...known,value:2,unit:""},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:{status:"ready",source:"fixture",cnc:false,printer:false,laser:true,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false}};
driver.send({kind:"machine_snapshot",snapshot:snap});
let external:unknown[]=[];const local=(e:readonly CoreEffect[])=>{external.push(...e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)));return e};
async function arrive(e:readonly CoreEffect[],expected:string){const r=local(e).find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"||r.path!==expected)throw Error("expected "+expected+" "+JSON.stringify(r));return frame(local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL("examples/interface-sets/laser/"+r.path,root)).bytes()})))}
const pre=await arrive(driver.send({kind:"start",interface_id:"laser",entry_screen:"laser-preflight.yaml"}),"laser-preflight.yaml");
const n=pre.nodes.find(x=>x.kind==="button"&&x.text==="Focus"&&x.interaction.enabled);if(!n)throw Error("Focus missing");
const f=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}})));if(f.focus_id!==n.id)throw Error("Focus target");
const v=await arrive(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}),"laser-focus.yaml");
let review=null;const o=v.nodes.find(x=>x.kind==="button"&&x.text==="Set G55 Z origin…"&&x.interaction.enabled);if(o){driver.send({kind:"input",event:{kind:"focus",node_id:o.id,source:"button",timestamp:driver.now+1,repeat:false}});const e=local(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));const r=e.find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"||r.path!=="shared/machine-v1/motion/zero-work-origin.yaml")throw Error("review route");const rev=frame(local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL(paths[2],root)).bytes()})));review=rev.nodes.filter(x=>x.text||x.a11y.label).map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}));}const nodes=v.nodes.filter(x=>x.text||x.a11y.label).map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}));
records.push({width,height,shape,mode,nodes,review,external});
}catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual native laser preflight Focus, synthetic mapped/unmapped/missing Z. No jog or origin activated.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
