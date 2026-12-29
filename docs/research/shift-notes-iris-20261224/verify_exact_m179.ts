import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,load_controller_screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/machine-v1/common/motion.yaml","examples/shared-screens/machine-v1/motion/jog-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const axis={value:20,unit:"mm",observed_at:1000,validity:"known"} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:axis,y:axis,z:axis},outputs:{},temperatures:{},job:{state:"idle"},alarms:[]};

for(const [width,height] of [[800,480],[720,360],[1280,720]] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot});
  const path="shared/machine-v1/common/motion.yaml";let v=frame(await load_controller_screen(driver,"laser",path,path));
  const values=[["fresh",snapshot],["stale_y",{...snapshot,timestamp:1001,axes:{...snapshot.axes,y:{...axis,validity:"stale"}}}],["all_stale",{...snapshot,timestamp:1002,axes:{x:{...axis,validity:"stale"},y:{...axis,validity:"stale"},z:{...axis,validity:"stale"}}}],["no_status",{...snapshot,timestamp:0}],["missing_axes",{...snapshot,timestamp:1003,axes:{},configured_axes:{X:"x",Y:"y",Z:"z"}}],["unmapped_axes",{...snapshot,timestamp:1004,axes:{x:axis,y:axis,z:axis},configured_axes:{}}],["recovered",{...snapshot,timestamp:1005}]] as [string,MachineSnapshot][];
  let unexpected=0;
  const exact=()=>v.nodes.find(n=>n.a11y.label==="Exact move");
  for(const [name,next] of values){
   if(name!=="fresh"){const e=driver.send({kind:"machine_snapshot",snapshot:next});unexpected+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;v=frame(e);}
   const n=exact();const reason=v.nodes.filter(n=>n.kind==="text"&&/unavailable|waiting|no reading|stale|not mapped|axis/i.test(n.text??"")).map(n=>({id:n.id,text:n.text,clip:n.clip}));
   records.push({width,height,name,exact:n?{id:n.id,text:n.text,enabled:n.interaction.enabled,clip:n.clip,bounds:n.bounds,a11y:n.a11y}:null,reason,unexpected});
  }
 }catch(e){errors.push({width,height,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual native WASM passive laser motion screen, seven observation scenarios. No movement or navigation activation.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
