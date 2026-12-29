import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal-small/coordinate-systems.yaml","examples/interface-sets/universal-small/coordinate-system.yaml","examples/interface-sets/universal-small/work-offset.yaml","examples/interface-sets/universal-large/coordinate-systems.yaml","examples/interface-sets/universal-large/coordinate-system.yaml","examples/interface-sets/universal-large/work-offset.yaml","examples/interface-sets/cnc/coordinate-systems.yaml","examples/interface-sets/cnc/coordinate-system.yaml","examples/interface-sets/cnc/work-offset.yaml","examples/shared-screens/machine-v1/motion/coordinate-systems.yaml","examples/shared-screens/machine-v1/motion/coordinate-system.yaml","examples/shared-screens/machine-v1/motion/work-offset.yaml","examples/interface-sets/universal-small/probe.yaml","examples/interface-sets/universal-large/probe.yaml","examples/shared-screens/machine-v1/common/probe.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes();
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:true,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:true,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"rpm",tool_count:0,unmapped_count:0};
const m=(value:number,unit:string)=>({value,unit,validity:"known" as const,observed_at:1000});
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"query.status":true,"query.endstops":true},axes:{},configured_axes:{Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile,probe:"unknown"};
const cases=[["universal-small","probe.yaml",240,240,"round"],["universal-small","probe.yaml",256,144,"rect"],["universal-small","probe.yaml",640,172,"rect"],["universal-small","probe.yaml",320,240,"rect"],["universal-small","probe.yaml",360,360,"round"],["universal-large","probe.yaml",800,480,"rect"],["universal-large","probe.yaml",1280,720,"rect"],["cnc","shared/machine-v1/common/probe.yaml",240,240,"round"],["cnc","shared/machine-v1/common/probe.yaml",640,172,"rect"],["cnc","shared/machine-v1/common/probe.yaml",800,480,"rect"]] as const;

const records:unknown[]=[],errors:unknown[]=[];
for(const [family,path,width,height,shape] of cases){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:{...snap,axes:{z:m(12,"mm")},work_offset:m(2,""),probe:"open"}});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,path)));
  const initial=v.nodes.map(n=>n.id);
  const ids=family==="universal-large"?["n25","n27","n23"]:family==="universal-small"&&width===256?["n8","n10","n6"]:["n9","n11","n7"];
  let machine=0;
  const upd=(effects:readonly CoreEffect[])=>{machine+=effects.filter(e=>e.kind==="machine_request"||e.kind==="setting_write").length;if(effects.some(e=>e.kind==="render"))v=frame(effects);return effects;};
  const button=(id:string)=>v.nodes.find(n=>n.id===id);
  const act=async(id:string)=>{
   upd(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
   const focused=button(id);
   const effects=upd(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));
   const read=effects.find(e=>e.kind==="read_content");
   if(!read||read.kind!=="read_content")throw Error("Route not requested at "+id);
   upd(await deliver_authored(driver,read));return {path:read.path,focused:focused?.clip,hasVisibleFocus:!!focused&&focused.clip.height>0&&focused.clip.width>0};
  };
  const back=()=>upd(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  const initialLabels=ids.slice(0,2).map(id=>button(id)?.text);
  const toInspect=await act(ids[0]);
  const g55=button(ids[2]);const grid=typeof g55?.text==="string"&&g55.text.includes("G55")&&g55.text.includes("active");
  const toDetail=await act(ids[2]);
  const detail=v.nodes.filter(n=>n.text?.includes("G55")||n.text?.includes("12 mm")).map(n=>({id:n.id,text:n.text,clip:n.clip}));
  back();const returnedGrid=button(ids[2])?.text;
  back();const returnedProbe=ids.slice(0,2).map(id=>button(id)?.text);
  const toChange=await act(ids[1]);const change=v.nodes.filter(n=>n.text?.includes("G55")||n.text?.includes("Select work system")).map(n=>({id:n.id,text:n.text}));
  back();const final=ids.slice(0,2).map(id=>button(id)?.text);
  records.push({family,path,width,height,shape,initialLabels,toInspect,grid,g55:g55?.text,toDetail,detail,returnedGrid,returnedProbe,toChange,change,final,machine});
 }catch(e){errors.push({family,path,width,height,error:String(e)})}finally{d?.runtime.dispose();}
}
console.log(JSON.stringify({scope:"Native WASM actual authored Probe, inspect list+G55 detail, separate change picker and Back; no action to set work origin. All machine/setting effects intercepted.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
