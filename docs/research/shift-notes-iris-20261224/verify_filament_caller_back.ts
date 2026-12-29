// M169 / D16: actual demo guide through a synthetic caller; no machine operations.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["demos/3d-printer/filament-guide.yaml","demos/3d-printer/filament.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[480,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const bytes=await Bun.file(new URL("demos/3d-printer/filament-guide.yaml",root)).bytes();
const menu=await Bun.file(new URL("demos/3d-printer/filament.yaml",root)).bytes();
for(const [width,height,shape] of sizes)for(const mode of ["graph-default","explicit-history"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;let forbidden=0;
  const passive=(e:readonly CoreEffect[])=>{forbidden+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;return e};
  const origin=frame(driver.load(screen("origin",[{id:"origin",kind:"button",text:"Open filament guide",events:{activate:[{kind:"navigate",target:"filament-guide.yaml",mode:"push",...(mode==="explicit-history"?{arguments:{operation:"load",return_path:"history"}}:{})}]}}],{initial_focus:"origin",session_defaults:{filament:"Unloaded"}})));
  const press=(id:string)=>{passive(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"button",repeat:false,timestamp:driver.now+1}}));return passive(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));};
  const read=press("origin").find(e=>e.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No guide route");
  const opened=frame(passive(driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes})));
  const confirm=opened.nodes.find(n=>n.id==="filament_load_confirmation");
  const confirmationAvailable=!!confirm&&confirm.interaction.enabled;
  const completed=confirmationAvailable?frame(press(confirm!.id)):opened;
  const done=completed.nodes.find(n=>n.id===confirm?.id);
  const soleBack=completed.nodes.filter(n=>n.kind==="button"&&n.text==="Back");
  if(soleBack.length!==1)throw Error("Expected single Back, got "+soleBack.map(n=>n.id));
  const back=soleBack[0]!;
  const result=press(back.id),next=result.find(x=>x.kind==="read_content");
  const returned=frame(next&&next.kind==="read_content"?passive(driver.send({kind:"content_loaded",key:next.key,path:next.path,bytes:menu})):result);
  const returns=returned.screen_instance_id===origin.screen_instance_id&&returned.focus_id===origin.focus_id;
  records.push({size:[width,height],shape,mode,backLabel:back.text,backId:back.id,backClip:back.clip,backBounds:back.bounds,confirmationAvailable,completion:done?.text,completionDisabled:!done?.interaction.enabled,route:driver.runtime.get_snapshot().screen_path,returns,forbidden,passed:returns&&forbidden===0&&confirmationAvailable&&done?.text==="Demo filament loaded"&&!done?.interaction.enabled});
 }catch(e){errors.push({size:[width,height],shape,mode,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Actual authored demo guide, synthetic caller graph-default vs explicit return, in-memory only; no physical or visual result",expectedCases:sizes.length*2,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length*2||rr.some(r=>!r.passed))process.exitCode=1;
