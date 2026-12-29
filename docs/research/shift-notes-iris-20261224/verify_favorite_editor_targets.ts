// M174: actual favorite settings screen, controlled synthetic host results; no host writes dispatched.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/gestures-v1/favorite-settings.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts","native/host-linux/src/pi_favorites.cpp"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[480,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const destinations=[{key:"prepare.yaml",text:"Preparation"},{key:"job-review.yaml",text:"Review job"}];
for(const [width,height,shape] of sizes)for(const available of [true,false]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;let unexpected=0;
  const passive=(e:readonly CoreEffect[])=>{unexpected+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"||x.kind==="read_content").length;return e};
  const origin=frame(driver.load(screen("origin",[{id:"origin",kind:"button",text:"Origin"}],{initial_focus:"origin"})));
  driver.send({kind:"host_root_changed",root:"settings",value:{favorites:{available,busy:false,status:available?"Choose a destination":"Favorites unavailable",entries:[],selected_id:"",label:"",kind:"open_screen",path:"",targets_status:available?"Choose a validated package destination":"No package destinations",destinations:available?destinations:[]}},rejected:[]});
  const read=driver.send({kind:"navigate",target:"shared/gestures-v1/favorite-settings.yaml",mode:"push"}).find(x=>x.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No editor route");
  let v=frame(passive(await deliver_authored(driver,read)));
  const initial=v.nodes.find(n=>n.id==="favorite_settings_destinations"),status=v.nodes.find(n=>n.id==="favorite_settings_status"),add=v.nodes.find(n=>n.id==="favorite_settings_add");
  const names=initial?.list_items?.map(i=>({key:i.key,text:i.text}))??[];
  let focusClip=false,selectedWrite:unknown=null,selectionEffects:string[]=[];
  if(available){
   const f=passive(driver.send({kind:"input",event:{kind:"focus",node_id:"favorite_settings_destinations",source:"button",repeat:false,timestamp:driver.now+1}}));if(f.some(e=>e.kind==="render"))v=frame(f);
   const list=v.nodes.find(n=>n.id==="favorite_settings_destinations");
   focusClip=!!list&&list.clip.width>0&&list.clip.height>0&&list.interaction.focused;
   const e=driver.send({kind:"input",event:{kind:"select_item",node_id:"favorite_settings_destinations",item_key:"prepare.yaml",source:"touch",repeat:false,timestamp:driver.now+1}});
   selectionEffects=e.map(x=>x.kind);
   selectedWrite=e.find(x=>x.kind==="setting_write")??null;
   unexpected+=e.filter(x=>x.kind==="machine_request"||x.kind==="read_content"||(x.kind==="setting_write"&&(x.key!=="favorites.path"||x.value!=="prepare.yaml"))).length;
   if(e.some(e=>e.kind==="render"))v=frame(e);
  }
  const focus=passive(driver.send({kind:"input",event:{kind:"focus",node_id:"favorite_settings_close",source:"button",repeat:false,timestamp:driver.now+1}}));if(focus.some(e=>e.kind==="render"))v=frame(focus);
  const back=v.nodes.find(n=>n.id==="favorite_settings_close"),stop=v.nodes.find(n=>n.id==="favorite_settings_stop");
  const visible=(n:typeof back)=>!!n&&n.bounds.width===n.clip.width&&n.bounds.height===n.clip.height&&n.clip.height>0;
  const restored=frame(passive(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})));
  const returns=restored.screen_instance_id===origin.screen_instance_id&&restored.focus_id===origin.focus_id;
  const expectedWrite=!!selectedWrite&&typeof selectedWrite==="object"&&"key"in selectedWrite&&selectedWrite.key==="favorites.path"&&"value"in selectedWrite&&selectedWrite.value==="prepare.yaml";
  records.push({size:[width,height],shape,available,status:status?.text,names,addEnabled:add?.interaction.enabled,focusClip,selectedWrite,selectionEffects,backBounds:back?.bounds,backClip:back?.clip,stopBounds:stop?.bounds,stopClip:stop?.clip,backVisible:visible(back),stopVisible:visible(stop),returns,unexpected,passed:visible(back)&&visible(stop)&&returns&&unexpected===0&&(available?JSON.stringify(names)===JSON.stringify(destinations)&&focusClip&&expectedWrite&&add?.interaction.enabled:!add?.interaction.enabled&&status?.text==="Favorites unavailable")});
 }catch(e){errors.push({size:[width,height],shape,available,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Actual authored favorite editor, synthetic host destinations and inert setting effect inspection only, rectangular clip evidence",expectedCases:sizes.length*2,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length*2||rr.some(r=>!r.passed))process.exitCode=1;
