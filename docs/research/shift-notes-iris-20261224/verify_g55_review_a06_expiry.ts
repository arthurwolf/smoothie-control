import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,deliver_bytes,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/cnc/coordinate-systems.yaml","examples/interface-sets/cnc/coordinate-system.yaml","examples/interface-sets/cnc/zero-work-origin.yaml","examples/interface-sets/universal-small/coordinate-systems.yaml","examples/interface-sets/universal-small/coordinate-system.yaml","examples/interface-sets/universal-small/zero-work-origin.yaml","examples/interface-sets/universal-large/coordinate-systems.yaml","examples/interface-sets/universal-large/coordinate-system.yaml","examples/interface-sets/universal-large/zero-work-origin.yaml","examples/shared-screens/machine-v1/motion/coordinate-systems.yaml","examples/shared-screens/machine-v1/motion/coordinate-system.yaml","examples/shared-screens/machine-v1/motion/zero-work-origin.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes();
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:true,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:true,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"rpm",tool_count:0,unmapped_count:0};
const m=(value:number,unit:string)=>({value,unit,validity:"known" as const,observed_at:1000});
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"query.status":true,"query.endstops":true,"work_offset":true,"work_offset.set":true},axes:{x:m(10,"mm"),y:m(20,"mm"),z:m(12,"mm")},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile,probe:"unknown"};
const cases=[["cnc","coordinate-systems.yaml",480,480,"rect"],["cnc","coordinate-systems.yaml",800,480,"rect"],["cnc","coordinate-systems.yaml",256,144,"rect"],["cnc","coordinate-systems.yaml",240,240,"round"],["universal-small","coordinate-systems.yaml",480,480,"rect"],["universal-small","coordinate-systems.yaml",256,144,"rect"],["universal-small","coordinate-systems.yaml",240,240,"round"],["universal-large","coordinate-systems.yaml",800,480,"rect"]] as const;

const records:unknown[]=[],errors:unknown[]=[];
for(const [family,path,width,height,shape] of cases.filter(x=>x[2]===256))for(const scenario of ["stale","unavailable","session"]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});

  const driver=d;const snapshot={...snap,work_offset:m(2,"")};
  driver.send({kind:"machine_snapshot",snapshot});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,path)));
  let machine=0;
  const upd=(effects:readonly CoreEffect[])=>{machine+=effects.filter(e=>e.kind==="machine_request"||e.kind==="setting_write").length;if(effects.some(e=>e.kind==="render"))v=frame(effects);return effects;};
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button").map(n=>({id:n.id,text:n.text,label:n.a11y.label,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const initial=details();
  const open=async(id:string)=>{
   upd(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
   const effects=upd(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));
   const read=effects.find(e=>e.kind==="read_content");if(!read||read.kind!=="read_content")throw Error("No read from "+id);if(read.path.endsWith("zero-work-origin.yaml") && family!=="universal-large"){
    const name=read.path.startsWith("shared/")?"shared":family==="cnc"?"shared":family;
    const candidate=await Bun.file(new URL("./A06-"+name+"-origin-review-isolated-candidate.yaml",import.meta.url)).bytes();
    upd(await deliver_bytes(driver,read,candidate));
   }else upd(await deliver_authored(driver,read));
  };
  const g55=v.nodes.find(n=>n.kind==="button"&&n.text?.includes("G55")&&n.text.includes("active"));if(!g55?.interaction.enabled)throw Error("No active G55 inspect button");
  await open(g55.id);const inspect=details();
  const shortcut=v.nodes.find(n=>n.kind==="button"&&n.text==="Set G55 origin…");if(!shortcut?.interaction.enabled)throw Error("No G55 origin review shortcut");
  await open(shortcut.id);const review=details();
  const changed=upd(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:driver.now+1,...(scenario==="stale"?{work_offset:{...m(2,""),validity:"stale"}}:scenario==="unavailable"?{work_offset:undefined}:{session_id:2})}}));const afterChange=details();
  upd(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));const back=details();
  records.push({family,path,width,height,shape,scenario,initial,inspect,review,afterChange,back,machine});

 }catch(e){errors.push({family,path,width,height,error:String(e)})}finally{d?.runtime.dispose();}
}
console.log(JSON.stringify({scope:"Actual G55 inspect and zero-origin review, passive active-system change to G56; no origin action activated or external effect.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
