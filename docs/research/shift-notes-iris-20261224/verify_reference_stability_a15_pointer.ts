import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/cnc/home.yaml","examples/interface-sets/cnc/milling-preflight.yaml","examples/shared-screens/machine-v1/common/homing.yaml","examples/shared-screens/machine-v1/jobs/file-browser.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[480,480,"rect"],[800,480,"rect"],[256,144,"rect"],[240,240,"round"]] as const;
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:true,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:true,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"spindle",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"rpm",tool_count:0,unmapped_count:0};
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"query.homing":true,home:true},axes:{x:m,y:m,z:m},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile};
for(const [width,height,shape] of sizes)for(const delayed of [false,true]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:snap});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,"cnc","home.yaml")));
  const events:unknown[]=[];
  const update=(e:readonly CoreEffect[])=>{events.push(...e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"));if(e.some(x=>x.kind==="render"))v=frame(e);return e};
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const focus=(label:string)=>{const n=v.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);if(!n?.interaction.enabled)throw Error("No enabled "+label+" available "+JSON.stringify(details()));update(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));return n.id};
  const activate=()=>update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));
  const open=async(label:string)=>{focus(label);const q=activate().find(e=>e.kind==="read_content");if(!q||q.kind!=="read_content")throw Error("No route for "+label);update(await deliver_authored(driver,q));return q.path};
  const setup=await open("Setup");
  const fileId=focus("Choose file and return"),fileBefore=details().find(n=>n.id===fileId);
  const reference=await open("Reference axes"),referenceBefore=details();
  const refreshId=focus("Refresh reference status");
  const started=activate(),request=started.find(e=>e.kind==="machine_request");
  if(!request||request.kind!=="machine_request"||JSON.stringify(request.intent)!==JSON.stringify({kind:"query",query_kind:"homing"}))throw Error("Not exact synthetic query");
  const pending=details();
  const finish=()=>update(driver.send({kind:"machine_completed",key:request.key,delivery_state:"acknowledged",result:{ok:true,value:null}},delayed?500:1));
  if(!delayed)finish();
  update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  const fileReturn=details().find(n=>n.id===fileId),returnedFocus=v.focus_id;
  if(delayed)finish();
  const fileLate=details().find(n=>n.id===fileId),fileFocus=focus("Choose file and return"),fileFinal=details().find(n=>n.id===fileId);
  const b=fileBefore!.bounds;const x=b.x+b.width/2,y=b.y+b.height/2;const q=(["pointer_down","pointer_up"] as const).flatMap(kind=>update(driver.send({kind:"input",event:{kind,id:1,x,y,timestamp:driver.now+1,source:"touch",repeat:false}}))).find(e=>e.kind==="read_content");if(!q||q.kind!=="read_content")throw Error("No file route at remembered pointer centre");
  records.push({width,height,shape,delayed,setup,reference,referenceBefore,refreshId,pending,fileBefore,fileReturn,fileLate,fileFinal,fileFocus,returnedFocus,filePath:q.path,events});
 }catch(e){errors.push({width,height,shape,delayed,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual native CNC Setup/reference read-only synthetic query, immediate/delayed and back; no homing or motion. File picker navigation only.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
