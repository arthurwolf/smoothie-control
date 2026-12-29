import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal-small/z-offset.yaml","examples/interface-sets/universal-large/z-offset.yaml","examples/shared-screens/machine-v1/common/z-offset.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes();
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:true,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:true,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"rpm",tool_count:0,unmapped_count:0};
const m=(value:number,unit:string)=>({value,unit,validity:"known" as const,observed_at:1000});
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"z_offset":true},axes:{z:m(12,"mm")},configured_axes:{Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile,probe:"open"};
const cases=[["universal-small","z-offset.yaml",240,240,"round"],["universal-small","z-offset.yaml",256,144,"rect"],["universal-small","z-offset.yaml",640,172,"rect"],["universal-small","z-offset.yaml",320,240,"rect"],["universal-small","z-offset.yaml",360,360,"round"],["universal-large","z-offset.yaml",800,480,"rect"],["universal-large","z-offset.yaml",1280,720,"rect"],["cnc","shared/machine-v1/common/z-offset.yaml",240,240,"round"],["cnc","shared/machine-v1/common/z-offset.yaml",640,172,"rect"],["cnc","shared/machine-v1/common/z-offset.yaml",800,480,"rect"]] as const;

const results:unknown[]=[],errors:unknown[]=[];
for(const [family,path,width,height,shape] of cases)for(const modality of ["keyboard","touch_done"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:snap});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,path)));
  let unintended=0;
  const inert=(e:readonly CoreEffect[])=>{unintended+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;if(e.some(x=>x.kind==="render"))v=frame(e);return e;};
  const field=()=>v.nodes.find(n=>n.id==="z_offset");
  const apply=()=>v.nodes.find(n=>n.a11y.label==="Apply home Z offset");
  const texts=()=>v.nodes.filter(n=>n.kind==="text"&&/draft|applies|homing/i.test(n.text??"")).map(n=>({id:n.id,text:n.text,bounds:n.bounds,clip:n.clip}));
  const initial={field:field()?.value,enabled:apply()?.interaction.enabled,texts:texts()};
  const focus=()=>inert(driver.send({kind:"input",event:{kind:"focus",node_id:"z_offset",source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const type=(text:string)=>inert(driver.send({kind:"input",event:{kind:"text",text,edit_mode:"replace",source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const commit=()=>inert(driver.send({kind:"input",event:modality==="keyboard"?{kind:"key",key:"Enter",modifiers:[],pressed:true,source:"keyboard",repeat:false,timestamp:driver.now+1}:{kind:"activate",source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  focus();type("0.2");
  const beforeEnter={value:field()?.value,text:field()?.text,enabled:apply()?.interaction.enabled,texts:texts()};
  commit();const afterEnter={value:field()?.value,text:field()?.text,enabled:apply()?.interaction.enabled,texts:texts()};
  inert(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  const read=driver.send({kind:"navigate",target:path,mode:"push"}).find(e=>e.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("Reopen missing");
  inert(await deliver_authored(driver,read));const reopened={value:field()?.value,enabled:apply()?.interaction.enabled,texts:texts()};
  inert(driver.send({kind:"machine_snapshot",snapshot:{...snap,session_id:2,timestamp:1001}}));
  const replaced={value:field()?.value,enabled:apply()?.interaction.enabled,texts:texts()};
  results.push({family,width,height,shape,modality,initial,beforeEnter,afterEnter,reopened,replaced,unintended});
 }catch(e){errors.push({family,width,height,modality,error:String(e)})}finally{d?.runtime.dispose();}
}
console.log(JSON.stringify({scope:"Native WASM authored Home Z offset; keyboard and synthetic touch Done event sequence, typed draft and Enter, Back/reopen, replacement session. No apply activation and no host machine effects.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),results,errors},null,2));
