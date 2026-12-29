// M015/N/L2: distinguish cached file list from an acknowledged refresh. Synthetic read effects only.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const sizes=[["universal-large",800,480,"rect"],["universal-large",600,400,"rect"],["universal-small",320,240,"rect"],["universal-small",256,144,"rect"],["universal-small",640,172,"rect"],["universal-small",360,360,"round"],["universal-small",240,240,"round"]] as const;
const paths=["examples/interface-sets/universal-large/jobs.yaml","examples/interface-sets/universal-small/jobs.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
for(const [family,width,height,shape] of sizes)for(const populated of [false,true]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d, snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"job.list":true,"job.select":true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},job_listing:{complete:true,entries:populated?[{path:"/sd/revision.nc",kind:"unknown",selectable:true}]:[]}};
  driver.send({kind:"machine_snapshot",snapshot});
  let opened=await deliver_authored(driver,request_controller_screen(driver,family,"jobs.yaml"));
  let v=frame(opened);
  let initialRequests=opened.filter(e=>e.kind==="machine_request");
  // A cached complete list should need no automatic query; handle an explicit refresh only.
  if(initialRequests.length)throw Error("Unexpected auto query of complete cache: "+JSON.stringify(initialRequests));
  const refresh=v.nodes.find(n=>n.a11y.label==="Refresh files"&&n.interaction.enabled);
  if(!refresh)throw Error("No refresh action");
  const focus=driver.send({kind:"input",event:{kind:"focus",node_id:refresh.id,source:"button",repeat:false,timestamp:driver.now+1}});
  const e=driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}});
  const requests=e.filter(x=>x.kind==="machine_request");
  if(requests.length!==1||requests[0]!.intent.kind!=="job_list")throw Error("Unexpected synthetic command "+JSON.stringify(requests));
  const p=frame(e);const pending=p.nodes.filter(n=>n.text&&/Checking|loading|refreshing|Reading/i.test(n.text)).map(n=>({id:n.id,text:n.text,clip:n.clip}));
  const duplicate=driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:1001}}).filter(x=>x.kind==="machine_request").length;
  const failure=driver.send({kind:"machine_completed",key:requests[0]!.key,delivery_state:"not_sent",result:{ok:false,error:{code:"timeout",message:"Synthetic read timeout",retryable:false}}});
  const f=frame(failure),failureLabels=f.nodes.filter(n=>n.text&&/timed out|timeout|failed|cannot read|not sent|no reply/i.test(n.text)).map(n=>({id:n.id,text:n.text,clip:n.clip}));
  const retry=f.nodes.find(n=>n.a11y.label==="Refresh files"&&n.interaction.enabled);
  const noMachine=focus.filter(x=>x.kind==="machine_request").length===0&&failure.filter(x=>x.kind==="machine_request").length===0&&duplicate===0;
  records.push({family,size:[width,height],shape,populated,pending,failureLabels,refreshDisabledWhilePending:!p.nodes.find(n=>n.a11y.label==="Refresh files")?.interaction.enabled,retryEnabled:!!retry,syntheticRequest:requests[0]!.intent,noMachine,passed:pending.some(n=>n.text?.includes("Checking folder"))&&failureLabels.some(n=>n.text?.includes("timed out"))&&!!retry&&noMachine});
 }catch(e){errors.push({family,size:[width,height],shape,populated,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Current authored file browser + existing WASM, only synthetic intercepted job_list; no actual controller, no persistence, not pixel evidence",expectedCases:sizes.length*2,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length*2||rr.some(r=>!r.passed))process.exitCode=1;
