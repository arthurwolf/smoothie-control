// D11/D12: actual demo caller and shared gesture settings, two synthetic reported unavailable reasons.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["demos/3d-printer/settings.yaml","examples/shared-screens/gestures-v1/settings.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[480,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const demo=await Bun.file(new URL("demos/3d-printer/settings.yaml",root)).bytes();
for(const [width,height,shape] of sizes)for(const reason of ["Special presses unavailable","Connect one keyboard with F2 and F3"]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;let forbidden=0,unexpected=0;
  const passive=(e:readonly CoreEffect[])=>{forbidden+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;return e};
  driver.send({kind:"host_root_changed",root:"settings",value:{available:true,display:{reduced_motion:false},gestures:{available:false,busy:false,status:reason}},rejected:[]});
  const start=driver.send({kind:"start",interface_id:"demo",entry_screen:"settings.yaml"}).find(x=>x.kind==="read_content");
  if(!start||start.kind!=="read_content")throw Error("No demo settings route");
  const original=frame(passive(driver.send({kind:"content_loaded",key:start.key,path:start.path,bytes:demo})));
  const opener=original.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Special presses");
  if(!opener)throw Error("No Special presses opener");
  const f=frame(passive(driver.send({kind:"input",event:{kind:"focus",node_id:opener.id,source:"keyboard",repeat:false,timestamp:driver.now+1}})));
  const full=(n:typeof opener)=>!!n&&n.clip.height>0&&n.clip.width>0&&JSON.stringify(n.bounds)===JSON.stringify(n.clip);
  const openerRevealed=full(f.nodes.find(n=>n.id===opener.id));
  const read=passive(driver.send({kind:"input",event:{kind:"activate",source:"keyboard",repeat:false,timestamp:driver.now+1}})).find(x=>x.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No gesture settings route");
  let v=frame(passive(await deliver_authored(driver,read)));
  const status=v.nodes.find(n=>n.id==="gesture_settings_status"),inputs=v.nodes.find(n=>n.id==="gesture_settings_inputs");
  const initialStatusFull=full(status),initialInputsFull=full(inputs);
  const hidden=["gesture_settings_slots","gesture_settings_actions","gesture_settings_long","gesture_settings_gap","gesture_settings_test"].every(id=>!v.nodes.some(n=>n.id===id));
  if(!inputs)throw Error("No input capabilities route");
  const capability=passive(driver.send({kind:"input",event:{kind:"focus",node_id:inputs.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));unexpected+=capability.filter(x=>x.kind==="read_content").length;v=frame(capability);
  const focusedInputs=v.nodes.find(n=>n.id===inputs.id),inputsRevealed=full(focusedInputs);
  const back=passive(driver.send({kind:"input",event:{kind:"back",source:"keyboard",repeat:false,timestamp:driver.now+1}}));unexpected+=back.filter(x=>x.kind==="read_content").length;
  const returned=frame(back),returnedOpener=returned.nodes.find(n=>n.id===opener.id);
  const restores=returned.screen_instance_id===original.screen_instance_id&&returned.focus_id===opener.id;
  records.push({size:[width,height],shape,reason,openerRevealed,status:status?.text,statusBounds:status?.bounds,statusClip:status?.clip,initialStatusFull,initialInputsFull,inputsRevealed,hidden,restores,returnBounds:returnedOpener?.bounds,returnClip:returnedOpener?.clip,returnFull:full(returnedOpener),forbidden,unexpected,passed:openerRevealed&&status?.text===reason&&initialStatusFull&&initialInputsFull&&inputsRevealed&&hidden&&restores&&full(returnedOpener)&&forbidden===0&&unexpected===0});
 }catch(e){errors.push({size:[width,height],shape,reason,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Actual authored demo settings and shared settings with synthetic reported reasons; in-memory clip/focus and route evidence, no pixels or actual device",expectedCases:sizes.length*2,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length*2||rr.some(r=>!r.passed))process.exitCode=1;
