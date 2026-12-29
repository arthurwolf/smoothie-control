import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/printer/home.yaml","examples/interface-sets/printer/heaters.yaml","examples/shared-screens/machine-v1/outputs/with-extruder/heater-presets.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"],[480,480,"rect"]] as const;
for(const [width,height,shape] of sizes)for(const mode of ["dual-hotends","dual-beds"]){
let d:Driver|undefined;
try {
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d;let external:unknown[]=[];const local=(e:readonly CoreEffect[])=>{external.push(...e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)));return e};
const m={value:0,unit:"celsius",validity:"known",observed_at:1000} as const;
const hotend=mode.includes("hotend"),bed=mode.includes("bed");
const devices=[...(hotend?[{kind:"hotend",id:"hotend_1",label:"Nozzle 1",unit:"celsius",role:"hotend",controllable:true,tool:0}]:[]),...(mode==="dual-hotends"?[{kind:"hotend",id:"hotend_2",label:"Nozzle 2",unit:"celsius",role:"hotend",controllable:true,tool:1}]:[]),...(bed?[{kind:"heater",id:"bed_1",label:"Bed 1",unit:"celsius",role:"bed",controllable:true}]:[]),...(mode==="dual-beds"?[{kind:"heater",id:"bed_2",label:"Bed 2",unit:"celsius",role:"bed",controllable:true}]:[])];
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{set_output:true},axes:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{...(hotend&&mode!=="unknown-hotend"?{hotend_1:m}:{}),...(bed?{bed_1:{...m,value:22}}:{}),...(mode==="dual-hotends"?{hotend_2:{...m,value:80}}:{}),...(mode==="dual-beds"?{bed_2:{...m,value:60}}:{})},targets:{},alarms:[],job:{state:"idle"},interface_profile:{status:"ready",source:"fixture",cnc:false,printer:true,laser:false,plotter:false,lathe:false,extruder:hotend,heated_bed:bed,spindle:false,probe:false,fan:false,hotend_output:hotend?"hotend_1":"",bed_output:bed?"bed_1":"",devices,tool_count:mode==="dual-hotends"?2:hotend?1:0,unmapped_count:0}};
driver.send({kind:"machine_snapshot",snapshot:snap});
async function arrive(e:readonly CoreEffect[],expected?:string){const r=local(e).find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"||(expected&&r.path!==expected))throw Error("expected "+expected+" "+JSON.stringify(r));const file=r.path.startsWith("shared/")?"examples/shared-screens/"+r.path.slice(7):"examples/interface-sets/printer/"+r.path;return {path:r.path,view:frame(local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL(file,root)).bytes()})))}}
function detail(v:RenderFrame){return v.nodes.filter(x=>x.text||x.a11y.label).map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}));}
const {view:home}=await arrive(driver.send({kind:"start",interface_id:"printer",entry_screen:"home.yaml"}),"home.yaml");
const title=hotend?"Hotend":"Build plate";
const n=home.nodes.find(x=>x.kind==="button"&&x.a11y.label===title&&x.interaction.enabled);
let dest=null;
if(n){const f=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}})));if(f.focus_id!==n.id)throw Error("focus "+title);const q=await arrive(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));let choiceResults=[];if(q.path==="heaters.yaml"){for(const button of q.view.nodes.filter(x=>x.kind==="button"&&/^(Nozzle|Bed) [12]$/.test(x.text??""))){const f2=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:button.id,source:"button",timestamp:driver.now+1,repeat:false}})));if(f2.focus_id!==button.id)throw Error("choice focus");const pp=await arrive(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));const replacement={...snap,session_id:2,timestamp:2000};const stale=frame(local(driver.send({kind:"machine_snapshot",snapshot:replacement})));choiceResults.push({text:button.text,path:pp.path,nodes:detail(pp.view),stale:detail(stale)});break;const back=frame(local(driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}})));if(back.focus_id!==button.id)throw Error("choice Back");}}dest={path:q.path,nodes:detail(q.view),choiceResults,focusFull:f.nodes.find(x=>x.id===n.id)?.bounds,focusClip:f.nodes.find(x=>x.id===n.id)?.clip}}
records.push({width,height,shape,mode,home:detail(home),dest,external});
}catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Native Printer Home thermal status and passive destinations, mapped single/multi and missing/cold; no heat preset activated.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
