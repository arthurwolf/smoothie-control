import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,load_controller_screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/machine-v1/common/motion.yaml","examples/shared-screens/machine-v1/motion/jog-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const axis={value:20,unit:"mm",observed_at:1000,validity:"known"} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:axis,y:axis,z:axis},outputs:{},temperatures:{},job:{state:"idle"},alarms:[]};
for(const modality of ["normalized","raw_swipe"] as const)for(const stale of ["fresh","stale_y","stale_all","no_status"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:800,height:480}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot});
  const path="shared/machine-v1/common/motion.yaml";
  let v=frame(await load_controller_screen(driver,"laser",path,path));
  const menu=v.nodes.find(n=>n.a11y.label==="Jog Y"),wheel=v.nodes.find(n=>n.a11y.label==="XY jog wheel");
  if(!menu||!wheel)throw Error("Initial menu or wheel absent");
  let machine:unknown[]=[],reads:string[]=[],diags:unknown[]=[];
  const update=(effects:readonly CoreEffect[])=>{machine.push(...effects.filter(e=>e.kind==="machine_request").map(e=>e.intent));reads.push(...effects.filter(e=>e.kind==="read_content").map(e=>e.path));diags.push(...effects.filter(e=>e.kind==="diagnostic").map(e=>e.error));if(effects.some(e=>e.kind==="render"))v=frame(effects);return effects;};
  const raw=(kind:"pointer_down"|"pointer_move"|"pointer_up",x:number,y:number)=>update(driver.send({kind:"input",event:{kind,id:1,x,y,source:"touch",timestamp:driver.now+1,repeat:false}}));
  const menuState=()=>{const r=v.nodes.find(n=>n.id===menu.id);return r?{id:r.id,label:r.a11y.label,clip:r.clip,bounds:r.bounds,enabled:r.interaction.enabled}:null;};
  if(modality==="normalized")update(driver.send({kind:"input",event:{kind:"scroll",node_id:wheel.id,dx:0,dy:277,source:"touch",timestamp:driver.now+1,repeat:false}}));
  else {raw("pointer_down",131,370);for(const y of [340,300,260,220,180,140,100,93])raw("pointer_move",131,y);raw("pointer_up",131,93);}
  const scrolled=menuState();
  for(const timestamp of [2000,3000,4000])update(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp,axes:{...snapshot.axes,y:{...axis,value:timestamp/1000,observed_at:timestamp}}}},1000));
  const afterFresh=menuState();
  const staleAxis={...axis,validity:"stale" as const};
  const expired={...snapshot,timestamp:stale==="no_status"?0:4001,axes:stale==="stale_y"?{...snapshot.axes,y:staleAxis}:stale==="stale_all"?{x:staleAxis,y:staleAxis,z:staleAxis}:snapshot.axes};
  if(stale!=="fresh")update(driver.send({kind:"machine_snapshot",snapshot:expired},20000));
  else update(driver.send({kind:"tick"},20000));
  const afterExpired=menuState();
  raw("pointer_down",134,152);const tap=raw("pointer_up",134,152);
  const read=tap.find(e=>e.kind==="read_content");
  let returned=null;
  if(read?.kind==="read_content"){update(await deliver_authored(driver,read));update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));returned=menuState();}
  records.push({modality,stale,scrolled,afterFresh,afterExpired,machine,reads,diags,returned});
 }catch(e){errors.push({modality,stale,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual native WASM laser movement menu, normalized scroll/raw touch points, synthetic passive observations and expiry, original intended menu tap. All machine effects intercepted, never delivered.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
