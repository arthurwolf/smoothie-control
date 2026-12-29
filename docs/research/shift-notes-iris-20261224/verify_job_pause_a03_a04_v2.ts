import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const families=["lathe","cnc","laser","marlin","plotter","printer","prusa","smoothie-glcd","universal","universal-small","universal-large"];
const paths=[...families.flatMap(x=>["examples/interface-sets/"+x+"/home.yaml","examples/interface-sets/"+x+"/job.yaml"]),"examples/shared-screens/machine-v1/common/job.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const axis={value:12,unit:"mm",observed_at:1000,validity:"known"} as const;
for(const family of families)for(const [width,height] of [[800,480]] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height}});const driver=d;
  const printer=["printer","prusa","marlin","smoothie-glcd"].includes(family);
  const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer,cnc:!printer&&family!=="lathe"&&family!=="laser"&&family!=="plotter",laser:family==="laser",plotter:family==="plotter",lathe:family==="lathe",extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};

  const base:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Run",timestamp:1000,capabilities:{"job.pause":true,"query.status":true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"unknown"},interface_profile:profile};
  driver.send({kind:"machine_snapshot",snapshot:base});let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,"home.yaml")));
  const requests:unknown[]=[];
  const update=(e:readonly CoreEffect[])=>{requests.push(...e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"));if(e.some(x=>x.kind==="render"))v=frame(e);return e;};
  const details=()=>v.nodes.filter(n=>n.kind==="button"||n.kind==="text"||n.kind==="label").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const home=details();
  const job=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Current job");
  const direct=!job?.interaction.enabled;
  if(!direct)update(driver.send({kind:"input",event:{kind:"focus",node_id:job!.id,source:"button",repeat:false,timestamp:driver.now+1}}));
  const req=update(direct?driver.send({kind:"navigate",target:"job.yaml",mode:"push"}):driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})).find(e=>e.kind==="read_content");
  if(!req||req.kind!=="read_content")throw Error("Missing job route");update(await deliver_authored(driver,req));
  const beforeReport=details();
  const m=(value:number,unit:string)=>({value,unit,validity:"known" as const,observed_at:driver.now+1});
  const playback={state:"running",percent:m(37,"percent"),elapsed_s:m(754,"second"),remaining_s:m(1275,"second")};
  update(driver.send({kind:"machine_snapshot",snapshot:{...base,timestamp:driver.now+1,job:playback}}));
  const report=details(),pause=v.nodes.find(n=>n.a11y.label==="Pause");
  let pauseFocused;
  if(pause?.interaction.enabled){
   update(driver.send({kind:"input",event:{kind:"focus",node_id:pause.id,source:"button",repeat:false,timestamp:driver.now+1}}));
   pauseFocused=details().find(n=>n.id===pause.id);
  }
  update(driver.send({kind:"machine_snapshot",snapshot:{...base,timestamp:driver.now+1,capabilities:{"job.pause":false,"query.status":true},job:playback}}));
  const revoked=details();
  update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  const returnHome=details();
  records.push({family,width,height,direct,home,beforeReport,report,pauseFocused,revoked,returnHome,requests});

 }catch(e){errors.push({family,width,height,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Current Job from Home with unknown playback and progress-only report; capability-revocation passive snapshot; Pause focus only, never activated.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
