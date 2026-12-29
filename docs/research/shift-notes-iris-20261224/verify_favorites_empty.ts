// M091/A31: actual shared Favorites YAML via native WASM, isolated host fixtures.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url),paths=["examples/shared-screens/gestures-v1/favorites.yaml","examples/shared-screens/gestures-v1/favorite-settings.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts","native/host-linux/src/pi_favorites.cpp"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const;
for(const [width,height,shape] of sizes)for(const state of ["available","unavailable","unreported"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;let writes=0,requests=0;
  const passive=(e:readonly CoreEffect[])=>{writes+=e.filter(x=>x.kind==="setting_write").length;requests+=e.filter(x=>x.kind==="machine_request").length;return e};
  const origin=frame(driver.load(screen("origin",[{id:"origin_button",kind:"button",text:"Origin"}],{initial_focus:"origin_button"})));
  if(state!=="unreported")driver.send({kind:"host_root_changed",root:"settings",value:{favorites:{available:state==="available",busy:false,status:"Empty",entries:[],kind:"open_screen",destinations:[]}},rejected:[]});
  const read=driver.send({kind:"gesture_action",action:{kind:"favorites"},favorites:{version:1,entries:[]}}).find(x=>x.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No favorites request");
  const opened=frame(passive(await deliver_authored(driver,read)));
  const empty=opened.nodes.find(n=>n.id==="favorites_empty"),edit=opened.nodes.find(n=>n.id==="favorites_edit"),back=opened.nodes.find(n=>n.id==="favorites_close");
  if(!empty||!back)throw Error("Missing empty/back");
  const activate=(id:string)=>{passive(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"button",repeat:false,timestamp:driver.now+1}}));return passive(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));};
  let builder=false,editClip=false;
  if(edit){const f=frame(passive(driver.send({kind:"input",event:{kind:"focus",node_id:edit.id,source:"button",repeat:false,timestamp:driver.now+1}})));const n=f.nodes.find(x=>x.id===edit.id)!;editClip=JSON.stringify(n.bounds)===JSON.stringify(n.clip);const r=activate(edit.id).find(x=>x.kind==="read_content");if(r&&r.kind==="read_content"){const b=frame(passive(await deliver_authored(driver,r)));builder=b.nodes.some(n=>n.id==="favorite_settings_title"&&n.text==="Edit favorites");passive(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));}}
  const returned=frame(activate(back.id)),restored=returned.screen_instance_id===origin.screen_instance_id&&returned.focus_id===origin.focus_id;
  // Unavailable host must not suggest an unavailable editor; a status naming the actual host restriction is required.
  const honestStatus=state==="available"?empty.text==="No favorites yet":!!empty.text&&/unavailable|not supported|on this device|on this host/i.test(empty.text);
  const passed=honestStatus&&(state==="available"?!!edit&&edit.interaction.enabled&&editClip&&builder:!edit)&&restored&&writes===0&&requests===0;
  records.push({size:[width,height],shape,state,text:empty.text,editShown:!!edit,editClip,builder,restored,writes,requests,honestStatus,passed});
 }catch(e){errors.push({size:[width,height],shape,state,error:String(e)})}
 finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Synthetic reported host availability, actual authored YAML+existing WASM, not physical or visual evidence",expectedCases:sizes.length*3,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));
if(!stable||errors.length||rr.length!==sizes.length*3||rr.some(r=>!r.passed))process.exitCode=1;
