// M023: actual authored screen navigation, no machine connection or dispatch.
import { createHash } from "node:crypto";
import { COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect } from "../../../packages/contracts/src/index.ts";
import { config,Driver,frame,deliver_authored,request_controller_screen } from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const families=[
 ["universal-large",800,480,"rect"],["universal-large",1024,600,"rect"],["universal-large",600,400,"rect"],
 ["universal-small",320,240,"rect"],["universal-small",256,144,"rect"],["universal-small",172,640,"rect"],
 ["universal-small",640,172,"rect"],["universal-small",360,360,"round"],["universal-small",240,240,"round"],
 ["cnc",800,480,"rect"],["printer",800,480,"rect"]
] as const;
const sourcePaths=[...new Set(families.map(([f])=>f))].flatMap(f=>["job.yaml","job-recovery.yaml"].map(p=>"examples/interface-sets/"+f+"/"+p));
const hashPaths=[...sourcePaths,"examples/shared-screens/machine-v1/jobs/playback.yaml","examples/shared-screens/machine-v1/jobs/recovery.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts","packages/core/src/test/222-operator-playback-integration.test.ts"];
async function hashes(){const out:Record<string,string>={};for(const path of hashPaths){const f=Bun.file(new URL(path,root));out[path]=await f.exists()?createHash("sha256").update(await f.bytes()).digest("hex"):"absent";}return out;}
const before=await hashes();
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Unknown",timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"unknown"}};
const records:unknown[]=[],errors:unknown[]=[];
for(const [family,width,height,shape] of families){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;
  let sent=0;
  const passive=(effects:readonly CoreEffect[])=>{sent+=effects.filter(e=>e.kind==="machine_request").length;return effects};
  const activate=(id:string)=>{passive(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"button",repeat:false,timestamp:driver.now+1}}));return passive(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));};
  driver.send({kind:"machine_snapshot",snapshot});
  let job=frame(passive(await deliver_authored(driver,request_controller_screen(driver,family,"job.yaml"))));
  const initial=job.screen_instance_id,depth=driver.runtime.get_snapshot().stack_depth;
  for(let i=0;i<10;i++){
   const guidance=job.nodes.find(n=>n.kind==="button"&&(n.text==="Job recovery"||n.a11y.label==="Job recovery"));
   if(!guidance)throw Error("No Job recovery action");
   const read=activate(guidance.id).find(e=>e.kind==="read_content");
   if(!read||read.kind!=="read_content")throw Error("No recovery route read");
   const recovery=frame(passive(await deliver_authored(driver,read)));
   const recoveryDepth=driver.runtime.get_snapshot().stack_depth;
   const returnButton=recovery.nodes.find(n=>n.kind==="button"&&n.text==="Return to job");
   if(!returnButton)throw Error("No Return to job action; labels "+JSON.stringify(recovery.nodes.filter(n=>n.kind==="button").map(n=>n.text)));
   const after=activate(returnButton.id);
   const nextRead=after.find(e=>e.kind==="read_content");
   job=frame(nextRead&&nextRead.kind==="read_content"?passive(await deliver_authored(driver,nextRead)):after);
   const observedDepth=driver.runtime.get_snapshot().stack_depth;
   records.push({family,size:[width,height],shape,iteration:i+1,initialDepth:depth,recoveryDepth,observedDepth,returnedInstance:job.screen_instance_id===initial,focusRestored:job.focus_id===guidance.id,requests:sent,passed:recoveryDepth===depth+1&&observedDepth===depth&&job.screen_instance_id===initial&&job.focus_id===guidance.id&&sent===0});
  }
  const back=job.nodes.find(n=>n.kind==="button"&&n.text==="Back");
  if(!back)throw Error("No Back action on Job");
  const e=activate(back.id),r=e.find(e=>e.kind==="read_content");if(r&&r.kind==="read_content")passive(await deliver_authored(driver,r));
  const endDepth=driver.runtime.get_snapshot().stack_depth;
  records.push({family,size:[width,height],shape,iteration:"final Back",expectedDepth:depth-1,observedDepth:endDepth,requests:sent,passed:endDepth===depth-1&&sent===0});
 }catch(e){errors.push({family,size:[width,height],shape,error:String(e)})}
 finally{d?.runtime.dispose()}
}
const after=await hashes(),stable=JSON.stringify(before)===JSON.stringify(after),rr=records as {passed:boolean}[];
const summary={scope:"Current authored screen bytes, existing compiled native engine/compiler; no build, synthetic snapshots, in-memory focus/stack evidence only, parent is synthetic controller entry",expectedCaseCount:families.length*11,actualCaseCount:rr.length,passed:rr.filter(r=>r.passed).length,failed:rr.filter(r=>!r.passed).length,routeErrors:errors.length,inputsStable:stable,inputs:before,records,errors};
console.log(JSON.stringify(summary,null,2));if(!stable||errors.length||rr.length!==summary.expectedCaseCount||summary.failed)process.exitCode=1;
