import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type MachineInterfaceProfile} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored,authored_screen_bytes,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/lathe/home.yaml","examples/interface-sets/plotter/home.yaml","examples/interface-sets/lathe/jobs.yaml","examples/interface-sets/plotter/jobs.yaml","examples/shared-screens/machine-v1/jobs/controller-files.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:m,y:m,z:{...m,value:2}},machine_axes:{z:{...m,value:3}},work_axes:{z:{...m,value:2}},work_offset:{...m,value:2,unit:""},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}};
for(const family of ["lathe","plotter"])for(const [width,height,shape] of [sizes[0],sizes[4],sizes[8]])for(const scenario of ["active","race"]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});



  const driver=d;
  const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:false,laser:false,plotter:family==="plotter",lathe:family==="lathe",extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};
  const first="/sd/fixture-v1.nc",second="/sd/fixture-v2.nc";
  const active= scenario==="active";
  const base:MachineSnapshot={...snapshot,machine_state:active?"Run":"Idle",timestamp:1000,interface_profile:profile,capabilities:{"job.list":true,"job.select":true},job:active?{state:"running",path:first}:{state:"idle"},job_listing:{entries:[{kind:"unknown",selectable:true,path:first},{kind:"unknown",selectable:true,path:second}],complete:true}};
  driver.send({kind:"machine_snapshot",snapshot:base});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,"home.yaml")));
  const requests:unknown[]=[];
  const update=(e:readonly CoreEffect[])=>{requests.push(...e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"));if(e.some(x=>x.kind==="render"))v=frame(e);return e};
  const input=()=>({timestamp:driver.now+1,source:"button" as const,repeat:false});
  const focus=(node_id:string)=>update(driver.send({kind:"input",event:{...input(),kind:"focus",node_id}}));
  const activate=()=>update(driver.send({kind:"input",event:{...input(),kind:"activate"}}));
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button"||n.id==="controller_files").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled,keys:n.list_keys}));
  const initial=details(),home=v.screen_instance_id;
  const files=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Files on the controller");if(!files?.interaction.enabled)throw Error("No Files route");
  focus(files.id);const q=activate().find(e=>e.kind==="read_content");if(!q||q.kind!=="read_content")throw Error("Missing Files content");let req=q;
  const candidate=await Bun.file(new URL("./M191-controller-files-compact-isolated-candidate.yaml",import.meta.url)).bytes();
  for(let hops=0;hops<4;hops++){
   const out=update(driver.send({kind:"content_loaded",key:req.key,path:req.path,bytes:req.path.endsWith("controller-files.yaml")?candidate:await authored_screen_bytes(req)}));
   const next=out.find(e=>e.kind==="read_content");if(!next||next.kind!=="read_content"||out.some(e=>e.kind==="render"))break;req=next;
  }
  const picker=details();
  if(!v.nodes.find(n=>n.id==="controller_files")?.list_keys?.includes(second))throw Error("No fixture entry");
  update(driver.send({kind:"input",event:{...input(),source:"touch",kind:"select_item",node_id:"controller_files",item_key:second}}));
  const inspected=details();let refusal=undefined;
  const choose=v.nodes.find(n=>n.id==="file_choose");
  if(!choose)throw Error("Missing select action");
  if(active&&choose.interaction.enabled)throw Error("Active selection unexpectedly enabled; no attempt made");
  if(!active){
   if(!choose.interaction.enabled)throw Error("Idle selection not enabled");
   focus(choose.id);const effects=activate();const request=effects.find(e=>e.kind==="machine_request"&&e.intent.kind==="job_select");
   if(!request||request.kind!=="machine_request")throw Error("No synthetic request");
   // Never deliver to a machine; complete only inside the isolated Driver.
   update(driver.send({kind:"machine_snapshot",snapshot:{...base,machine_state:"Run",timestamp:driver.now+1,job:{state:"running",path:first}}}));
   update(driver.send({kind:"machine_completed",key:request.key,delivery_state:"not_sent",result:{ok:false,error:{code:"permission_denied",message:"Synthetic active file selection refusal",retryable:false}}}));
   refusal=details();
  }
  const after=[];
  for(let n=0;n<3&&v.screen_instance_id!==home;n++){
   update(driver.send({kind:"input",event:{...input(),kind:"back"}}));after.push({screen:v.screen_instance_id,details:details()});
  }
  const returned=v.screen_instance_id===home,final=details();
  records.push({family,width,height,shape,scenario,initial,picker,inspected,refusal,after,returned,final,requests});

 }catch(e){errors.push({family,width,height,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Native lathe/plotter home and Files, active browse and isolated idle/running selection-refusal race. Synthetic request is intercepted by Driver, no external delivery or live machine.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
