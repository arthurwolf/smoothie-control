// D10: actual gesture settings, synthetic host round-trip; never apply settings to the device.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/gestures-v1/settings.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[480,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const;
for(const [width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;let unexpected=0;
  const passive=(e:readonly CoreEffect[])=>{unexpected+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"||x.kind==="read_content").length;return e};
  const origin=frame(driver.load(screen("origin",[{id:"origin",kind:"button",text:"Origin"}],{initial_focus:"origin"})));
  function host(on:boolean){return passive(driver.send({kind:"host_root_changed",root:"settings",value:{available:true,display:{reduced_motion:on},gestures:{available:false}},rejected:[]}));}
  host(false);
  const read=driver.send({kind:"navigate",target:"shared/gestures-v1/settings.yaml",mode:"push"}).find(x=>x.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No settings route");
  let v=frame(passive(await deliver_authored(driver,read)));
  for(const on of [false,true]){
   const f=passive(driver.send({kind:"input",event:{kind:"focus",node_id:"gesture_settings_reduced_motion.hit",source:"button",repeat:false,timestamp:driver.now+1}}));if(f.some(x=>x.kind==="render"))v=frame(f);
   const node=v.nodes.find(n=>n.id==="gesture_settings_reduced_motion.hit"),state=v.nodes.find(n=>n.id==="gesture_settings_motion_state");
   const full=(n:typeof node)=>!!n&&n.clip.width>0&&n.clip.height>0&&JSON.stringify(n.clip)===JSON.stringify(n.bounds);
   const e=driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}});
   const writes=e.filter(x=>x.kind==="setting_write");unexpected+=e.filter(x=>x.kind==="machine_request"||x.kind==="read_content").length;
   const exact=writes.length===1&&writes[0]!.key==="display.reduced_motion"&&writes[0]!.value===!on;
   const ack=host(!on);if(ack.some(x=>x.kind==="render"))v=frame(ack);
   else if(e.some(x=>x.kind==="render"))v=frame(e);
   const next=v.nodes.find(n=>n.id==="gesture_settings_motion_state"),nextNode=v.nodes.find(n=>n.id==="gesture_settings_reduced_motion.hit");
   records.push({size:[width,height],shape,on,prior:state?.text,priorFull:full(state),controlFull:full(node),focused:node?.interaction.focused,writes,ack:next?.text,ackFull:full(next),ackControlFull:full(nextNode),unexpected,passed:state?.text===(on?"On":"Off")&&full(state)&&full(node)&&node?.interaction.focused&&exact&&next?.text===(!on?"On":"Off")&&full(next)&&full(nextNode)&&unexpected===0});
  }
  const back=frame(passive(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}})));
  const returns=back.screen_instance_id===origin.screen_instance_id&&back.focus_id===origin.focus_id;
  records.push({size:[width,height],shape,case:"return",returns,unexpected,passed:returns&&unexpected===0});
 }catch(e){errors.push({size:[width,height],shape,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Authored current settings, isolated artificial host acknowledgement, existing WASM, rectangular clip not physical or visual evidence",expectedCases:sizes.length*3,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length*3||rr.some(r=>!r.passed))process.exitCode=1;
