// M123: actual current Home screen with keyboard-only synthetic input.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const sizes=[["cnc",480,480,"rect"],["cnc",800,480,"rect"],["cnc",320,240,"rect"],["printer",480,480,"rect"],["laser",480,480,"rect"],["universal-large",800,480,"rect"],["universal-small",256,144,"rect"],["universal-small",360,360,"round"],["universal-small",240,240,"round"],["universal-small",172,640,"rect"],["universal-small",640,172,"rect"]] as const;
const paths=[...new Set(sizes.map(x=>"examples/interface-sets/"+x[0]+"/home.yaml")),"packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}};
for(const [family,width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"none",capabilities:{motion:true,input_touch:false,input_keyboard:true},viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;
  driver.send({kind:"machine_snapshot",snapshot});driver.send({kind:"input_availability_changed",touch:false,keyboard:true});
  const read=driver.send({kind:"start",interface_id:family,entry_screen:"home.yaml"}).find(e=>e.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No home request");
  let view=frame(await deliver_authored(driver,read));
  const instance=view.screen_instance_id;
  const keys=["Tab","Backspace","ArrowDown","ArrowDown","ArrowDown","ArrowDown","ArrowUp","ArrowUp","Escape","Tab"] as const;
  for(const [index,key] of keys.entries()){
   const prior=view.nodes.find(n=>n.id===driver.runtime.get_snapshot().focus_id);
   let error:string|undefined;let effects:readonly CoreEffect[]=[];
   try{effects=driver.send({kind:"input",event:{kind:"key",key,pressed:true,modifiers:[],source:"keyboard",repeat:false,timestamp:driver.now+1}});}catch(e){error=String(e);}
   const candidates=prior&&key==="ArrowDown"?view.nodes.filter(n=>n.kind==="button"&&n.interaction.enabled&&n.clip.width>0&&n.clip.height>0&&n.bounds.y>=prior.bounds.y+prior.bounds.height-1&&Math.min(n.bounds.x+n.bounds.width,prior.bounds.x+prior.bounds.width)-Math.max(n.bounds.x,prior.bounds.x)>Math.min(n.bounds.width,prior.bounds.width)*0.5):[];
   if(effects.some(e=>e.kind==="render"))view=frame(effects);
   const state=driver.runtime.get_snapshot();
   const node=view.nodes.find(n=>n.id===state.focus_id);
   const visible=!!node&&node.clip.width>0&&node.clip.height>0;
   const fullyVisible=visible&&JSON.stringify(node!.clip)===JSON.stringify(node!.bounds);
   const focus=!!node&&node.interaction.focused;
   const requests=effects.filter(e=>e.kind==="machine_request"||e.kind==="setting_write"||e.kind==="read_content").length;
   records.push({family,size:[width,height],shape,index,key,focusId:state.focus_id,focused:focus,visible,fullyVisible,clip:node?.clip,bounds:node?.bounds,stack:state.stack_depth,instanceStable:state.screen_instance_id===instance,requests,error,prior:prior?.id,directlyBelow:candidates.map(n=>n.id),downStayedOnSameRow:key==="ArrowDown"&&!!prior&&!!node&&Math.abs(node.bounds.y-prior.bounds.y)<1&&candidates.length>0,diagnostics:effects.filter(e=>e.kind==="diagnostic").map(e=>e.error.code),passed:visible&&focus&&state.stack_depth===1&&state.screen_instance_id===instance&&requests===0&&!error});
   try{driver.send({kind:"input",event:{kind:"key",key,pressed:false,modifiers:[],source:"keyboard",repeat:false,timestamp:driver.now+1}});}catch(e){/* Key-up errors are not counted as independent press outcomes. */}
  }
 }catch(e){errors.push({family,size:[width,height],shape,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Actual authored home entry, synthetic keyboard-only events, existing WASM; focus node and rectangular clip only; no browser pixels or machine effects",expectedCases:sizes.length*10,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length*10||rr.some(r=>!r.passed))process.exitCode=1;
