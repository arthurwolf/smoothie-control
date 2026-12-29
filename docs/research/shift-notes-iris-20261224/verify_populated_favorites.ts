// M176: open saved favorites in actual authored launcher, inspect approved synthetic destination route only.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type FavoriteConfiguration,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored,encode} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/gestures-v1/favorites.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[480,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const favorites:FavoriteConfiguration={version:1,entries:[{id:"prepare",label:"Preparation",action:{kind:"open_screen",path:"prepare.yaml"}},{id:"review",label:"Review job",action:{kind:"open_screen",path:"job-review.yaml"}},{id:"settings",label:"Settings",action:{kind:"open_screen",path:"settings.yaml"}}]};
for(const [width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;let forbidden=0,unexpectedReads=0;
  const passive=(e:readonly CoreEffect[])=>{forbidden+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;unexpectedReads+=e.filter(x=>x.kind==="read_content").length;return e};
  const origin=frame(driver.load(screen("origin",[{id:"origin",kind:"button",text:"Origin"}],{initial_focus:"origin"})));
  driver.send({kind:"host_root_changed",root:"settings",value:{favorites:{available:true}},rejected:[]});
  const read=driver.send({kind:"gesture_action",action:{kind:"favorites"},favorites}).find(e=>e.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No favorites route");
  let v=frame(passive(await deliver_authored(driver,read)));
  const list=v.nodes.find(n=>n.kind==="list"),edit=v.nodes.find(n=>n.id==="favorites_edit");
  if(!list?.list_items)throw Error("No populated launcher list");
  const names=list.list_items.map(x=>({key:x.key,text:x.text}));
  const expected=favorites.entries.map(x=>({key:x.id,text:x.label}));
  const focus=(id:string)=>{const e=passive(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"button",repeat:false,timestamp:driver.now+1}}));if(e.some(x=>x.kind==="render"))v=frame(e)};
  focus("favorites_close");const close=v.nodes.find(n=>n.id==="favorites_close");
  const full=(n:typeof close)=>!!n&&n.clip.width>0&&n.clip.height>0&&JSON.stringify(n.bounds)===JSON.stringify(n.clip);
  focus("favorites_edit");const editFocused=v.nodes.find(n=>n.id==="favorites_edit");
  focus(list.id);
  const browsed=driver.send({kind:"input",event:{kind:"focus_next",source:"encoder",repeat:false,timestamp:driver.now+1}});
  forbidden+=browsed.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;
  const browseRead=browsed.find(e=>e.kind==="read_content");
  if(browseRead&&browseRead.kind==="read_content"){
   const targetFrame=frame(passive(driver.send({kind:"content_loaded",key:browseRead.key,path:browseRead.path,bytes:encode(JSON.stringify(screen("browse-target",[{id:"review",kind:"button",text:"Review"}],{initial_focus:"review"})))})));
   frame(passive(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}})));
   // Reopen independently, then touch the named row intentionally.
   const second=driver.send({kind:"gesture_action",action:{kind:"favorites"},favorites}).find(e=>e.kind==="read_content");
   if(!second||second.kind!=="read_content")throw Error("No reopened launcher");
   v=frame(passive(await deliver_authored(driver,second)));
  }else if(browsed.some(x=>x.kind==="render"))v=frame(browsed);
  const selected=v.nodes.find(n=>n.id===list.id)?.selected_key;
  const activation=driver.send({kind:"input",event:{kind:"select_item",node_id:list.id,item_key:"review",source:"touch",repeat:false,timestamp:driver.now+1}});
  forbidden+=activation.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;
  const target=activation.find(e=>e.kind==="read_content");let returns=false;
  if(target&&target.kind==="read_content"&&target.path==="job-review.yaml"){
   passive(driver.send({kind:"content_loaded",key:target.key,path:target.path,bytes:encode(JSON.stringify(screen("review-target",[{id:"review",kind:"button",text:"Review"}],{initial_focus:"review"})))}));
   const returned=frame(passive(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}})));
   returns=returned.screen_instance_id===origin.screen_instance_id&&returned.focus_id===origin.focus_id;
  }
  records.push({size:[width,height],shape,names,expected,selected,browseRead:browseRead?.path,target:target?.path,closeBounds:close?.bounds,closeClip:close?.clip,closeFullyVisible:full(close),editFullyVisible:full(editFocused),returns,forbidden,unexpectedReads,passed:JSON.stringify(names)===JSON.stringify(expected)&&!browseRead&&target?.path==="job-review.yaml"&&full(close)&&full(editFocused)&&returns&&forbidden===0&&unexpectedReads===0});
 }catch(e){errors.push({size:[width,height],shape,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Actual authored launcher with synthetic saved entries and synthetic destination content; inspect navigation effect without machine/host actions; rectangular clip only",expectedCases:sizes.length,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length||rr.some(r=>!r.passed))process.exitCode=1;
