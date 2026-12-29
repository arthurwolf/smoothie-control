import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_bytes} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/machine-v1/motion/move-axis.yaml","examples/interface-sets/laser/move-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const candidate=await Bun.file(new URL("./M184-move-axis-isolated-candidate-v2.yaml",import.meta.url)).bytes();
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:m,y:m,z:{...m,value:2}},machine_axes:{z:{...m,value:3}},work_axes:{z:{...m,value:2}},work_offset:{...m,value:2,unit:""},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}};
for(const family of ["laser"])for(const [width,height,shape] of sizes.slice(0,1).concat([sizes[4],sizes[8]]))for(const scenario of ["no-work","no-machine","no-system"]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:{...snapshot,...(scenario==="no-work"?{work_axes:{}}:scenario==="no-machine"?{machine_axes:{}}:{work_offset:undefined})}});
  const path=family==="laser"?"shared/machine-v1/motion/move-axis.yaml":"jog-axis.yaml";
  const read=driver.send({kind:"start",interface_id:family,entry_screen:"fixture.yaml"}).find(e=>e.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("Missing fixture");
  const opener=screen("fixture",[{kind:"button",id:"open",text:"Open",events:{activate:[{kind:"navigate",target:path,mode:"push",arguments:{axis:"z",mode:"fine"}}]}}]);
  let v=frame(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes:new TextEncoder().encode(JSON.stringify(opener))}));
  let unintended=0;
  const update=(effects:readonly CoreEffect[])=>{unintended+=effects.filter(e=>e.kind==="machine_request"||e.kind==="setting_write").length;if(effects.some(e=>e.kind==="render"))v=frame(effects);return effects;};
  const focus=(node_id:string)=>update(driver.send({kind:"input",event:{kind:"focus",node_id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  focus("open");const req=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})).find(e=>e.kind==="read_content");
  if(!req||req.kind!=="read_content")throw Error("Missing exact route");
  update(await deliver_bytes(driver,req,candidate));


  const details=()=>v.nodes.filter(n=>n.kind==="button"||n.kind==="text"||n.kind==="label").map(n=>({id:n.id,kind:n.kind,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,style:n.style,enabled:n.interaction.enabled}));
  const fine=details();
  const sw=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Coarse · 1 mm");
  if(!sw?.interaction.enabled)throw Error("Missing enabled coarse switch");
  focus(sw.id);const fineSwitch=details().find(n=>n.id===sw.id);
  const effects=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));
  const coarseReq=effects.find(e=>e.kind==="read_content");if(!coarseReq||coarseReq.kind!=="read_content")throw Error("Missing coarse route");update(await deliver_bytes(driver,coarseReq,candidate));
  const coarse=details();
  const ret=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Fine · 0.01 mm");
  if(!ret?.interaction.enabled)throw Error("Missing enabled fine switch");
  focus(ret.id);const coarseSwitch=details().find(n=>n.id===ret.id);
  const retEffects=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));
  const fineReq=retEffects.find(e=>e.kind==="read_content");if(!fineReq||fineReq.kind!=="read_content")throw Error("Missing fine return route");update(await deliver_bytes(driver,fineReq,candidate));
  const returned=details();
  records.push({family,width,height,shape,scenario,fine,fineSwitch,coarse,coarseSwitch,returned,unintended});

 }catch(e){errors.push({family,width,height,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Isolated candidate only, same native source and fixtures: paired frames and active work system in initial same text row.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
