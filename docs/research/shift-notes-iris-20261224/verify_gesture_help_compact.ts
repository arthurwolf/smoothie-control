// M090: exercise actual gesture help rows and reading area using synthetic events.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type GestureConfiguration,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/gestures-v1/gesture-help.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts","native/core/src/gesture_context.hpp"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[480,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const cfg:GestureConfiguration={version:1,long_ms:900,gap_ms:350,bindings:{enter:{long:{kind:"home"},double:{kind:"none"},triple:{kind:"favorites"}},next:{double:{kind:"open_screen",path:"prepare.yaml"},triple:{kind:"increment",value:5}}}};
for(const [width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;let unintended=0;
  const passive=(e:readonly CoreEffect[])=>{unintended+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"||x.kind==="read_content").length;return e};
  const origin=frame(driver.load(screen("origin",[{id:"origin",kind:"button",text:"Origin"}],{initial_focus:"origin"})));
  const read=driver.send({kind:"gesture_action",action:{kind:"gesture_help"},configuration:cfg}).find(x=>x.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No help route");
  let v=frame(passive(await deliver_authored(driver,read)));
  const list=v.nodes.find(n=>n.id==="gesture_help_entries");
  if(!list?.list_items)throw Error("No help entries");
  const items=list.list_items.map(x=>({key:x.key,text:x.text}));
  const unique=new Set(items.map(x=>x.key)).size===items.length;
  const required=[["enter-long","Home"],["enter-double","No action"],["enter-triple","Favorites"],["next-double","prepare.yaml"],["next-triple","5"]] as const;
  const selection=[];
  for(const [key,label] of required){
   const focused=passive(driver.send({kind:"input",event:{kind:"focus",node_id:list.id,source:"button",repeat:false,timestamp:driver.now+1}}));
   if(focused.some(x=>x.kind==="render"))v=frame(focused);
   for(let step=0;step<items.length+1;step++){
    if(v.nodes.find(n=>n.id===list.id)?.selected_key===key)break;
    const e=passive(driver.send({kind:"input",event:{kind:"focus_next",source:"encoder",repeat:false,timestamp:driver.now+1}}));
    if(e.some(x=>x.kind==="render"))v=frame(e);
   }
   const caption=v.nodes.find(n=>n.id==="gesture_help_caption"),selected=v.nodes.find(n=>n.id===list.id)?.selected_key;
   const labelCorrect=!!caption?.text?.includes(label);
   selection.push({key,label,selected,caption:caption?.text,captionHeight:caption?.bounds.height,captionClipHeight:caption?.clip.height,labelCorrect,pass:selected===key&&labelCorrect});
  }
  const last=v.nodes.find(n=>n.id==="gesture_help_caption");
  const startClip=last?.clip.height??0;
  let fullyReadable=false;
  for(let i=0;i<8;i++){
   const current=v.nodes.find(n=>n.id==="gesture_help_caption"),demo=v.nodes.find(n=>n.id==="gesture_help_demo");
   if(current&&current.clip.height===current.bounds.height&&current.clip.width===current.bounds.width&&demo&&demo.clip.height>0){fullyReadable=true;break;}
   const e=passive(driver.send({kind:"input",event:{kind:"scroll",node_id:"gesture_help_body",dx:0,dy:24,source:"pointer",timestamp:driver.now+1,repeat:false}}));
   if(e.some(x=>x.kind==="render"))v=frame(e);
  }
  const f=passive(driver.send({kind:"input",event:{kind:"focus",node_id:"gesture_help_close",source:"button",repeat:false,timestamp:driver.now+1}}));
  if(f.some(x=>x.kind==="render"))v=frame(f);
  const close=v.nodes.find(n=>n.id==="gesture_help_close");
  const closeVisible=!!close&&close.bounds.height===close.clip.height&&close.bounds.width===close.clip.width;
  const back=frame(passive(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}})));
  const restored=back.screen_instance_id===origin.screen_instance_id&&back.focus_id===origin.focus_id;
  records.push({size:[width,height],shape,items,unique,selection,startClip,fullyReadable,closeVisible,closeBounds:close?.bounds,closeClip:close?.clip,restored,unintended,passed:unique&&selection.every(s=>s.pass)&&fullyReadable&&closeVisible&&restored&&unintended===0});
 }catch(e){errors.push({size:[width,height],shape,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Current authored guide, actual existing native WASM, synthetic gesture bindings and inert selection, rectangular clipping not pixel evidence",expectedCases:sizes.length,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length||rr.some(r=>!r.passed))process.exitCode=1;
