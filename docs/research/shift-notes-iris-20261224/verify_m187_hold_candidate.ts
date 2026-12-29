import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type MachineInterfaceProfile} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_bytes,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/lathe/job.yaml","examples/interface-sets/plotter/job.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:m,y:m,z:{...m,value:2}},machine_axes:{z:{...m,value:3}},work_axes:{z:{...m,value:2}},work_offset:{...m,value:2,unit:""},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}};
for(const family of ["lathe","plotter"])for(const [width,height,shape] of [sizes[4]]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});


  const driver=d;
  const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:false,laser:false,plotter:family==="plotter",lathe:family==="lathe",extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};
  const base:MachineSnapshot={...snapshot,machine_state:"Run",timestamp:0,interface_profile:profile,capabilities:{},job:{state:"unknown"}};
  driver.send({kind:"machine_snapshot",snapshot:base});
  const candidate=await Bun.file(new URL("./M187-"+family+"-job-isolated-candidate.yaml",import.meta.url)).bytes();
  let v=frame(await deliver_bytes(driver,request_controller_screen(driver,family,"job.yaml"),candidate));
  let effects=0;
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const initial=details();
  const measure=(value:number,unit:string,validity:"known"|"stale"="known")=>({value,unit,validity,observed_at:driver.now+1});
  const feed=(job:MachineSnapshot["job"],machine_state="Run")=>{
    const out=driver.send({kind:"machine_snapshot",snapshot:{...base,machine_state,timestamp:driver.now+1,job}});
    effects+=out.filter(e=>e.kind==="machine_request"||e.kind==="setting_write").length;
    if(out.some(e=>e.kind==="render"))v=frame(out);
    return details();
  };
  const running=feed({state:"running"});
  const progress={state:"running",percent:measure(55,"percent"),elapsed_s:measure(1275,"second"),remaining_s:measure(345,"second")};
  const first=feed({...progress,reported_name:"fixture-v1.nc"}),second=feed({...progress,reported_name:"fixture-v2.nc"});
  const stale=feed({...progress,reported_name:"fixture-v2.nc",elapsed_s:measure(1275,"second","stale"),remaining_s:measure(345,"second","stale")});
  const verified=feed({...progress,path:"/sd/fixture-v2.nc",reported_name:"fixture-v2.nc"});
  const hold=feed({...progress,state:"running"},"Hold:0"),paused=feed({...progress,state:"paused"},"Idle"),pausing=feed({...progress,state:"pause_requested"},"Run");
  records.push({family,width,height,shape,hold,paused,pausing,effects});

 }catch(e){errors.push({family,width,height,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Native lathe and plotter Job screen passive snapshots: waiting, running no timing, distinct reported names, stale and confirmed path; no actions.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
