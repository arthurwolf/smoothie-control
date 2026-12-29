import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal-small/babystep.yaml","examples/interface-sets/universal-large/babystep.yaml","examples/shared-screens/machine-v1/common/babystep.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes();
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:true,cnc:false,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:true,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"rpm",tool_count:0,unmapped_count:0};
const m=(value:number,unit:string)=>({value,unit,validity:"known" as const,observed_at:1000});
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"babystep":true,"babystep.during_job":true},axes:{lift:m(12,"mm")},configured_axes:{Z:"lift"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile,probe:"unknown"};
const cases=[["universal-small","babystep.yaml",480,800,"rect"],["universal-small","babystep.yaml",172,640,"rect"],["universal-small","babystep.yaml",240,240,"round"],["universal-small","babystep.yaml",256,144,"rect"],["universal-small","babystep.yaml",640,172,"rect"],["universal-small","babystep.yaml",320,240,"rect"],["universal-small","babystep.yaml",360,360,"round"],["universal-large","babystep.yaml",800,480,"rect"],["universal-large","babystep.yaml",1280,720,"rect"],["cnc","shared/machine-v1/common/babystep.yaml",256,144,"rect"],["cnc","shared/machine-v1/common/babystep.yaml",240,240,"round"],["cnc","shared/machine-v1/common/babystep.yaml",640,172,"rect"],["cnc","shared/machine-v1/common/babystep.yaml",800,480,"rect"]] as const;

const records:unknown[]=[],errors:unknown[]=[];
for(const [family,path,width,height,shape] of cases){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;
  driver.send({kind:"machine_snapshot",snapshot:snap});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,path)));
  const capture=()=>v.nodes.filter(n=>n.kind==="text"&&(n.id==="reported-z-name"||n.id==="reported-z-step"||n.id==="total-adjustment-name"||n.text==="Reported Z"||n.text?.startsWith("Total adjustment")||n.text?.startsWith("Ready")||["12 mm","Not reported","Stale","Not mapped","Requires mm","No reading","Available during a job","Available only when Idle"].includes(n.text??""))).map(n=>({id:n.id,text:n.text,bounds:n.bounds,clip:n.clip}));
  const controls=()=>v.nodes.filter(n=>n.kind==="button"&&n.a11y.label?.startsWith("Z ")).map(n=>({id:n.id,label:n.a11y.label,enabled:n.interaction.enabled,clip:n.clip}));
  const known={items:capture(),controls:controls(),allText:v.nodes.filter(n=>n.kind==="text").map(n=>({id:n.id,text:n.text,clip:n.clip}))};
  let unexpected=0;
  const update=(snapshot:MachineSnapshot)=>{const effects=driver.send({kind:"machine_snapshot",snapshot});unexpected+=effects.filter(e=>e.kind==="machine_request"||e.kind==="setting_write").length;v=frame(effects);return {items:capture(),controls:controls()};};
  const stale=update({...snap,axes:{lift:{...m(12,"mm"),validity:"stale"}},timestamp:1001});
  const wrongUnit=update({...snap,axes:{lift:m(12,"degree")},timestamp:1002});
  const noReading=update({...snap,axes:{},timestamp:1003});
  const unmapped=update({...snap,axes:{z:m(99,"mm")},configured_axes:{},timestamp:1004});
  const idleOnly=update({...snap,capabilities:{babystep:true},machine_state:"Hold:0",job:{state:"paused"},timestamp:1005});
  const idleReady=update({...snap,capabilities:{babystep:true},timestamp:1006});
  records.push({family,width,height,shape,known,stale,wrongUnit,noReading,unmapped,idleOnly,idleReady,unexpected});
 }catch(e){errors.push({family,width,height,error:String(e)})}finally{d?.runtime.dispose();}
}
console.log(JSON.stringify({scope:"Live Z native authored screen, actual WASM geometry and text, synthetic controller snapshots. No actions activated.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
