import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const source=new URL("../../../examples/shared-screens/device-v1/responsive/display-settings.yaml",import.meta.url);
const sha=()=>Bun.file(source).bytes().then(b=>createHash("sha256").update(b).digest("hex"));
const before=await sha(),records:unknown[]=[],errors:unknown[]=[];
for(const [width,height,shape] of [[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  let unintended=0;
  const inert=(e:readonly CoreEffect[])=>{unintended+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;return e};
  const orig=frame(d.load(screen("origin",[{id:"origin",kind:"button",text:"Origin"}],{initial_focus:"origin"})));
  const entry=d.send({kind:"navigate",target:"shared/device-v1/responsive/display-settings.yaml",mode:"push"}).find(x=>x.kind==="read_content");
  if(!entry||entry.kind!=="read_content")throw Error("No authored route request");
  let v=frame(inert(await deliver_authored(d,entry)));
  const t=v.nodes.find(n=>n.id==="shared_title");
  const trace=[];
  for(const target of ["sound_enabled.hit","shared_back"]){
   const n=v.nodes.find(n=>n.id===target)||v.nodes.find(n=>n.id===target.replace(".hit",""));
   if(!n){trace.push({target,exists:false});continue;}
   const e=inert(d.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",repeat:false,timestamp:d.now+1}}));
   if(e.some(x=>x.kind==="render"))v=frame(e);
   const curr=v.nodes.find(x=>x.id===n.id);
   trace.push({target,id:n.id,exists:true,focused:v.focus_id===n.id,bounds:curr?.bounds,clip:curr?.clip,fullyVisible:!!curr&&curr.clip.width===curr.bounds.width&&curr.clip.height===curr.bounds.height&&curr.clip.width>0&&curr.clip.height>0});
  }
  const back=frame(inert(d.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:d.now+1}})));
  records.push({size:[width,height],shape,title:t?.text,titleBounds:t?.bounds,titleClip:t?.clip,titleWrap:t?.text_wrap,titleMaxLines:t?.text_max_lines,trace,backRestored:back.screen_instance_id===orig.screen_instance_id&&back.focus_id===orig.focus_id,unintended});
 }catch(e){errors.push({size:[width,height],shape,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Synthetic actual runtime, title and focus bounds, no activation of setting, no host actions, not pixel evidence.",sourceHash:before,stable:(await sha())===before,records,errors},null,2));
if(errors.length)process.exitCode=1;
