import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/laser/home.yaml","examples/interface-sets/laser/laser-preflight.yaml","examples/interface-sets/laser/laser-setup.yaml","examples/interface-sets/laser/laser-material.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:false,laser:true,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes:{x:m,y:m,z:m},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile};
for(const [width,height,shape] of [sizes[5]])for(const door of ["open","closed"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:{...snap,door}});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,"laser","home.yaml")));const homeId=v.screen_instance_id;
  let effects=0;
  const update=(e:readonly CoreEffect[])=>{effects+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;if(e.some(x=>x.kind==="render"))v=frame(e);return e};
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const open=async(label:string)=>{
   const n=v.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);
   if(!n?.interaction.enabled)throw Error("No enabled "+label);
   update(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
   const q=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})).find(e=>e.kind==="read_content");
   if(!q||q.kind!=="read_content")throw Error("No route for "+label);update(await deliver_authored(driver,q));return {id:n.id,path:q.path};
  };

  const home=details(),prepare=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Prepare");
  const focusBefore=v.focus_id;
  if(!prepare)throw Error("No Prepare");
  const f=update(driver.send({kind:"input",event:{kind:"focus",node_id:prepare.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const focused={id:v.focus_id,details:details(),effects:f.map(x=>x.kind)};
  const q=update(driver.send({kind:"navigate",target:"laser-material.yaml",mode:"push"})).find(e=>e.kind==="read_content");if(!q||q.kind!=="read_content")throw Error("No direct status read");update(await deliver_authored(driver,q));
  records.push({width,height,shape,door,home,prepare:{id:prepare.id,enabled:prepare.interaction.enabled,bounds:prepare.bounds,clip:prepare.clip},focusBefore,focused,status:details(),effects});

 }catch(e){errors.push({width,height,shape,door:door??"undefined",error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual native laser Home/Prepare/Enclosure status; passive absent, unknown, closed and open sensors; no machine actions.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
