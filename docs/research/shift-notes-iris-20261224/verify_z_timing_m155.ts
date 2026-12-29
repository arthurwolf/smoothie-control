import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal-small/leveling.yaml","examples/interface-sets/universal-large/leveling.yaml","examples/shared-screens/machine-v1/common/leveling.yaml","examples/shared-screens/machine-v1/common/z-offset-alt.yaml","examples/interface-sets/universal-small/z-offset.yaml","examples/interface-sets/universal-large/z-offset.yaml","examples/interface-sets/universal-small/babystep.yaml","examples/interface-sets/universal-large/babystep.yaml","examples/shared-screens/machine-v1/common/babystep.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes();
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:true,cnc:false,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:true,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"rpm",tool_count:0,unmapped_count:0};
const m=(value:number,unit:string)=>({value,unit,validity:"known" as const,observed_at:1000});
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"babystep":true,"babystep.during_job":true,"z_offset":true},axes:{lift:m(12,"mm")},configured_axes:{Z:"lift"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile,probe:"unknown"};
const cases=[["universal-small","babystep.yaml",480,800,"rect"],["universal-small","babystep.yaml",172,640,"rect"],["universal-small","babystep.yaml",240,240,"round"],["universal-small","babystep.yaml",256,144,"rect"],["universal-small","babystep.yaml",640,172,"rect"],["universal-small","babystep.yaml",320,240,"rect"],["universal-small","babystep.yaml",360,360,"round"],["universal-large","babystep.yaml",800,480,"rect"],["universal-large","babystep.yaml",1280,720,"rect"],["cnc","shared/machine-v1/common/babystep.yaml",256,144,"rect"],["cnc","shared/machine-v1/common/babystep.yaml",240,240,"round"],["cnc","shared/machine-v1/common/babystep.yaml",640,172,"rect"],["cnc","shared/machine-v1/common/babystep.yaml",800,480,"rect"]] as const;


const records:unknown[]=[],errors:unknown[]=[];
for(const [family,original,width,height,shape] of cases){
 let d:Driver|undefined;
 try{
  const path=original.replace("babystep.yaml","leveling.yaml");
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:snap});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,path)));
  const ids=family==="universal-large"?["n27","n28"]:width===256?["n10","n11"]:["n11","n12"];
  let unexpected=0;
  const update=(effects:readonly CoreEffect[])=>{unexpected+=effects.filter(e=>e.kind==="machine_request"||e.kind==="setting_write").length;if(effects.some(e=>e.kind==="render"))v=frame(effects);return effects;};
  const btn=(id:string)=>v.nodes.find(n=>n.id===id);
  const choices=ids.map(id=>btn(id)?{id,text:btn(id)?.text,clip:btn(id)?.clip,bounds:btn(id)?.bounds,enabled:btn(id)?.interaction.enabled}:null);
  const destinations=[];
  for(const id of ids){
   update(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
   const focus=btn(id);
   const effects=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));
   const read=effects.find(e=>e.kind==="read_content");if(!read||read.kind!=="read_content")throw Error("Missing route "+id);
   update(await deliver_authored(driver,read));const observed=v.nodes.filter(n=>n.kind==="text"&&/homing|reported z|total adjustment|live z/i.test(n.text??"")).map(n=>({id:n.id,text:n.text,clip:n.clip}));
   update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
   destinations.push({path:read.path,focus:{clip:focus?.clip,bounds:focus?.bounds},observed,returned:btn(id)?.text});
  }
  records.push({family,width,height,shape,choices,destinations,unexpected});
 }catch(e){errors.push({family,width,height,error:String(e)})}finally{d?.runtime.dispose();}
}
console.log(JSON.stringify({scope:"Actual native authored calibration choice, Live Z and Home Z destinations and Back; no machine effect delivered.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
