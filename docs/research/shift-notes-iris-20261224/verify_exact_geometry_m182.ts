import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/machine-v1/motion/jog-axis.yaml","examples/interface-sets/universal-small/jog-axis.yaml","examples/interface-sets/lathe/jog-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:m,y:m,z:m},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}};
for(const family of ["universal-small","laser","lathe"])for(const [width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot});
  const path=family==="laser"?"shared/machine-v1/motion/jog-axis.yaml":"jog-axis.yaml";
  const read=driver.send({kind:"start",interface_id:family,entry_screen:"fixture.yaml"}).find(e=>e.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("Missing fixture");
  const opener=screen("fixture",[{kind:"button",id:"open",text:"Open",events:{activate:[{kind:"navigate",target:path,mode:"push",arguments:{axis:"x",entry:"exact"}}]}}]);
  let v=frame(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes:new TextEncoder().encode(JSON.stringify(opener))}));
  let unintended=0;
  const update=(effects:readonly CoreEffect[])=>{unintended+=effects.filter(e=>e.kind==="machine_request"||e.kind==="setting_write").length;if(effects.some(e=>e.kind==="render"))v=frame(effects);return effects;};
  const focus=(node_id:string)=>update(driver.send({kind:"input",event:{kind:"focus",node_id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  focus("open");const req=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})).find(e=>e.kind==="read_content");
  if(!req||req.kind!=="read_content")throw Error("Missing exact route");
  update(await deliver_authored(driver,req));
  const details=()=>v.nodes.filter(n=>n.kind==="button"||n.kind==="number_input").map(n=>({id:n.id,kind:n.kind,label:n.a11y.label,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const initial=details();
  const field=v.nodes.find(n=>n.id==="precise_delta_x"),move=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Move by distance");
  if(!field||!move)throw Error("Missing numeric field or move action");
  focus(field.id);const fieldFocus=details().find(n=>n.id===field.id);
  update(driver.send({kind:"input",event:{kind:"text",text:"0.2",edit_mode:"replace",source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const typedEnabled=v.nodes.find(n=>n.id===move.id)?.interaction.enabled;
  update(driver.send({kind:"input",event:{kind:"key",key:"Enter",modifiers:[],pressed:true,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const afterCommit=details();focus(move.id);
  const moveFocus=details().find(n=>n.id===move.id);
  records.push({family,width,height,shape,initial,field:field.id,move:move.id,fieldFocus,typedEnabled,afterCommit,moveFocus,unintended});
 }catch(e){errors.push({family,width,height,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Exact authored editor native WASM, synthetic axis X entry and keyboard focus, no Move activation or machine requests.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
