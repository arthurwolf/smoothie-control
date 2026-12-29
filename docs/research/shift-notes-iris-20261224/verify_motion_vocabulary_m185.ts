import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type MachineInterfaceProfile} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/laser/motion.yaml","examples/shared-screens/machine-v1/common/motion.yaml","examples/shared-screens/machine-v1/common/motion-alt.yaml","examples/shared-screens/machine-v1/motion/motion-step-menu.yaml","examples/shared-screens/machine-v1/motion/move-axis.yaml","examples/interface-sets/laser/move-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:m,y:m,z:{...m,value:2}},machine_axes:{z:{...m,value:3}},work_axes:{z:{...m,value:2}},work_offset:{...m,value:2,unit:""},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}};
for(const family of ["laser"])for(const [width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});

  const driver=d;
  const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:false,laser:true,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};
  driver.send({kind:"machine_snapshot",snapshot:{...snapshot,interface_profile:profile}});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,"motion.yaml")));
  let unintended=0;
  const update=(effects:readonly CoreEffect[])=>{unintended+=effects.filter(e=>e.kind==="machine_request"||e.kind==="setting_write").length;if(effects.some(e=>e.kind==="render"))v=frame(effects);return effects;};
  const open=async(label:string)=>{
   const n=v.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);
   if(!n?.interaction.enabled)throw Error("No enabled "+label);
   update(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
   const focused=v.nodes.find(x=>x.id===n.id);
   const req=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})).find(e=>e.kind==="read_content");
   if(!req||req.kind!=="read_content")throw Error("No route for "+label);update(await deliver_authored(driver,req));return {id:n.id,path:req.path,focused:focused?.bounds,clip:focused?.clip};
  };
  const back=()=>update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  const texts=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip}));
  const caller=v.screen_instance_id,initial=texts(),routes=[];
  for(const [mode,dist] of [["Fine","0.01"],["Coarse","1"]]){
   const outer=initial.find(n=>n.label===mode+" · "+dist+" mm");
   if(!outer){routes.push({mode,reason:"No mode option in current active laser motion variant"});continue;}
   const chooser=await open(outer.label),menu=texts();
   const axis=await open("Z"),positioner=texts();
   back();const menuReturn=texts().some(n=>n.label==="Z");
   back();routes.push({mode,outer,chooser,menu,axis,positioner,menuReturn,callerReturn:v.screen_instance_id===caller,focus:v.focus_id});
  }
  records.push({family,width,height,shape,initial,routes,unintended});

 }catch(e){errors.push({family,width,height,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual current laser motion picker, axis chooser, fine/coarse navigation only; no movement activation.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
