// M092/M093: actual shared and demo timeout fields; inspect synthetic setting intents only.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/device-v1/responsive/display-settings.yaml","demos/3d-printer/display-settings.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[480,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const demoBytes=await Bun.file(new URL("demos/3d-printer/display-settings.yaml",root)).bytes();
for(const [width,height,shape] of sizes)for(const demo of [false,true]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;let unexpected=0;
  const host=(n:number)=>driver.send({kind:"host_root_changed",root:"settings",value:{available:true,display:{timeout_s:n}},rejected:[]});
  host(0);
  const path=demo?"display-settings.yaml":"shared/device-v1/responsive/display-settings.yaml";
  const read=driver.send({kind:"start",interface_id:demo?"demo":"cnc",entry_screen:path}).find(x=>x.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No display route");
  let v=frame(demo?driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes:demoBytes}):await deliver_authored(driver,read));
  const field=v.nodes.find(n=>n.id==="screen_timeout");if(!field)throw Error("No timeout field");
  const noWrite=(e:readonly CoreEffect[])=>{unexpected+=e.filter(x=>x.kind==="machine_request"||x.kind==="read_content"||x.kind==="setting_write").length;return e};
  const focus=(id:string)=>{const e=noWrite(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));if(e.some(x=>x.kind==="render"))v=frame(e);};
  const type=(text:string)=>{const e=noWrite(driver.send({kind:"input",event:{kind:"text",text,edit_mode:"replace",source:"keyboard",repeat:false,timestamp:driver.now+1}}));if(e.some(x=>x.kind==="render"))v=frame(e);};
  const enter=()=>driver.send({kind:"input",event:{kind:"key",key:"Enter",pressed:true,modifiers:[],source:"keyboard",repeat:false,timestamp:driver.now+1}});
  const full=(n:typeof field)=>!!n&&n.clip.height>0&&n.clip.width>0&&JSON.stringify(n.bounds)===JSON.stringify(n.clip);
  focus(field.id); const focused=v.nodes.find(n=>n.id===field.id); const initiallyFull=full(focused);
  type("4000");const invalid=enter(),invalidWrite=invalid.filter(x=>x.kind==="setting_write");
  const invalidDiag=invalid.filter(x=>x.kind==="diagnostic").map(x=>({code:x.error.code,message:x.error.message}));
  if(invalid.some(x=>x.kind==="render"))v=frame(invalid);
  const invalidNode=v.nodes.find(n=>n.id===field.id);
  const invalidText=invalidNode?.text;
  type("0030");const padded=v.nodes.find(n=>n.id===field.id)?.text;
  const corrected=enter(),writes=corrected.filter(x=>x.kind==="setting_write"),correctedDiag=corrected.filter(x=>x.kind==="diagnostic").map(x=>x.error.code);
  unexpected+=invalid.filter(x=>x.kind==="machine_request"||x.kind==="read_content").length+corrected.filter(x=>x.kind==="machine_request"||x.kind==="read_content").length;
  if(corrected.some(x=>x.kind==="render"))v=frame(corrected);
  const ack=host(30);unexpected+=ack.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"||x.kind==="read_content").length;
  if(ack.some(x=>x.kind==="render"))v=frame(ack);
  const summary=v.nodes.find(n=>n.id==="timeout_summary"),ackNode=v.nodes.find(n=>n.id===field.id);
  const next=v.nodes.find(n=>n.id==="reduce_display_motion.hit");if(next)focus(next.id);
  const final=v.nodes.find(n=>n.id===field.id);
  const goodWrite=writes.length===1&&writes[0]!.key==="display.timeout_s"&&writes[0]!.value===30;
  records.push({size:[width,height],shape,demo,initiallyFull,initialValue:field.value,invalidText,invalidDiag,invalidWrite,padded,writes,correctedDiag,ackText:ackNode?.text,summary:summary?.text,afterFocus:final?.text,unexpected,passed:initiallyFull&&invalidWrite.length===0&&invalidDiag.length>0&&goodWrite&&correctedDiag.length===0&&ackNode?.text==="30"&&summary?.text==="Off after 30 s"&&unexpected===0});
 }catch(e){errors.push({size:[width,height],shape,demo,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Current authored display settings, synthetic host acknowledgement and inert writes only. Validation diagnostics/runtime values, not actual host toast or pixel evidence.",expectedCases:sizes.length*2,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length*2||rr.some(r=>!r.passed))process.exitCode=1;
