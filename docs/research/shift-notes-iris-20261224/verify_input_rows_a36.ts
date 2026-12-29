import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const file="examples/shared-screens/device-v1/responsive/input-capabilities.yaml";
const paths=[file,"packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,600,"rect"],[480,480,"rect"],[480,220,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"],[640,172,"rect"],[320,240,"rect"],[256,144,"rect"],[1800,600,"rect"]] as const;
for(const [width,height,shape] of sizes) for(const device of ["keyboard","touch","pointer","buttons","encoder","joystick","gamepad"]) {
let d:Driver|undefined;
try {
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const driver=d,path="shared/device-v1/responsive/input-capabilities.yaml",bytes=await Bun.file(new URL(file,root)).bytes();
const r=driver.send({kind:"start",interface_id:"printer",entry_screen:path}).find(e=>e.kind==="read_content");
if(!r||r.kind!=="read_content")throw Error("no read");
driver.send({kind:"content_loaded",key:r.key,path,bytes});
const auto="input_"+device,off=auto+"_unavailable",on=auto+"_available",status=auto+"_status";
const events:unknown[]=[];
function details(v:ReturnType<typeof frame>){return Object.fromEntries([status,auto,off,on].map(id=>{const n=v.nodes.find(x=>x.id===id);return [id,n?{text:n.text,enabled:n.interaction.enabled,bounds:n.bounds,clip:n.clip}:null]}))}
const f=frame(driver.send({kind:"input",event:{kind:"focus",node_id:on,source:"keyboard",timestamp:driver.now+1,repeat:false}}));if(f.focus_id!==on)throw Error("focus on "+f.focus_id);
const m=driver.send({kind:"input",event:{kind:"focus_move",direction:"right",source:"keyboard",timestamp:driver.now+1,repeat:false}});const o=frame(m);if(o.focus_id!==off||m.some(x=>x.kind==="setting_write"))throw Error("right focus "+o.focus_id);
events.push({stage:"before off",focus:o.focus_id,details:details(o)});
for(const [value,expectedFocus] of [["unavailable",auto],["auto",off]]){
const effects=driver.send({kind:"input",event:{kind:"activate",source:"keyboard",timestamp:driver.now+1,repeat:false}});
const v=frame(effects),writes=effects.filter(x=>x.kind==="setting_write"),unexpected=effects.filter(x=>["machine_request","plugin_request"].includes(x.kind));
if(JSON.stringify(writes)!==JSON.stringify([{kind:"setting_write",key:"inputs."+device,value}])||unexpected.length||v.focus_id!==expectedFocus)throw Error("unexpected selection "+JSON.stringify({writes,focus:v.focus_id,unexpected}));
events.push({stage:value,focus:v.focus_id,details:details(v)});
}
records.push({width,height,shape,device,events});
}catch(e){errors.push({width,height,shape,device,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Focus/input row synthetic current native runtime, intercepted setting effects only",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
