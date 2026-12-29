import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/plotter/drawing-preflight.yaml","examples/interface-sets/plotter/zero-work-origin.yaml","examples/interface-sets/plotter/pen.yaml","examples/interface-sets/plotter/zero-g59-2.yaml","examples/shared-screens/machine-v1/motion/coordinate-systems.yaml","examples/shared-screens/machine-v1/motion/work-offset.yaml","examples/shared-screens/machine-v1/motion/zero-work-origin.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"],[480,480,"rect"]] as const;
for(const [width,height,shape] of sizes) for(const system of [2,8,0]){
let d:Driver|undefined;
try {
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d;let external:unknown[]=[];
const local=(e:readonly CoreEffect[])=>{external.push(...e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)));return e};
const reading={value:12,unit:"mm",validity:"known",observed_at:1000};
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{work_offset:true},axes:{},machine_axes:{},work_axes:{x:reading,y:{...reading,value:34}},work_offset:system?{...reading,value:system,unit:""}:undefined,configured_axes:{X:"x",Y:"y"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:{status:"ready",source:"fixture",cnc:false,printer:false,laser:false,plotter:true,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false}};
driver.send({kind:"machine_snapshot",snapshot:snap});
async function arrive(e:readonly CoreEffect[],expected:string){let next=local(e);for(let i=0;i<3;i++){const r=next.find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"){if(driver.runtime.get_snapshot().screen_path!==expected)throw Error("expected "+expected+" got "+driver.runtime.get_snapshot().screen_path);return frame(next)}const file=r.path.startsWith("shared/")?"examples/shared-screens/"+r.path.slice(7):"examples/interface-sets/plotter/"+r.path;next=local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL(file,root)).bytes()}))}throw Error("alias depth")}
function detail(v:RenderFrame){return v.nodes.filter(x=>x.text||x.a11y.label).map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}));}
function press(v:RenderFrame,label:string){const n=v.nodes.find(x=>x.kind==="button"&&x.interaction.enabled&&(x.text===label||x.a11y.label===label));if(!n)throw Error("missing "+label);const f=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}})));if(f.focus_id!==n.id)throw Error("focus "+label);return {id:n.id,effects:local(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}))}}
const pre=await arrive(driver.send({kind:"start",interface_id:"plotter",entry_screen:"drawing-preflight.yaml"}),"drawing-preflight.yaml");
const direct=press(pre,"Drawing origin");const raw=await arrive(direct.effects,"shared/machine-v1/motion/coordinate-systems.yaml");const rawChoices=detail(raw).filter(n=>n.kind==="button"&&/^G5[4-9](?:\.[123])?(?: · active)?$/.test(n.text??""));const rawBack=frame(local(driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}})));if(rawBack.focus_id!==direct.id)throw Error("raw Back");const penLink=press(rawBack,"Pen");const pen=await arrive(penLink.effects,"pen.yaml");const q=press(pen,"Drawing origin");const chooser=await arrive(q.effects,"shared/machine-v1/motion/work-offset.yaml");
const active=system===2?"G55":system===8?"G59.2":null;
const choices=chooser.nodes.filter(x=>x.kind==="button"&&/^G5[4-9](?:\.[123])?$/.test(x.text??""));
const activeRead=chooser.nodes.find(x=>/^Active(?: system)?:/.test(x.text??""));
const origin=chooser.nodes.filter(x=>x.kind==="button"&&/^Set G5.*origin/.test(x.text??""));
let review:unknown=null;
if(active){const button=origin.find(x=>x.text===("Set "+active+" origin…"));if(!button)throw Error("missing active review "+active);const p=press(chooser,button.text!);const v=await arrive(p.effects,system===8?"zero-g59-2.yaml":"shared/machine-v1/motion/zero-work-origin.yaml");review={nodes:detail(v),system:active};const back=frame(local(driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}})));if(back.focus_id!==p.id)throw Error("Back from review");}
const back=frame(local(driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}})));if(back.focus_id!==q.id)throw Error("Back Pen");
records.push({width,height,shape,system,rawChoices,activeRead:activeRead?detail(chooser).find(x=>x.id===activeRead.id):null,origin:origin.map(n=>detail(chooser).find(x=>x.id===n.id)),choices:choices.map(n=>detail(chooser).find(x=>x.id===n.id)),review,external});
}catch(e){errors.push({width,height,shape,system,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Plotter Drawing origin→shared system chooser→active origin review only, never selecting a system or zeroing.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
