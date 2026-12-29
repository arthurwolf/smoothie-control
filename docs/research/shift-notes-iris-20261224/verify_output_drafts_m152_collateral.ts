import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen,screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal-small/output-setpoint.yaml","examples/interface-sets/universal-large/output-setpoint.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes();
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:true,cnc:false,laser:false,plotter:false,lathe:false,extruder:true,heated_bed:true,spindle:true,probe:false,fan:true,hotend_output:"nozzle",bed_output:"bed",fan_output:"fan0",spindle_output:"spindle0",hotend_unit:"celsius",bed_unit:"celsius",fan_unit:"percent",spindle_unit:"rpm",tool_count:0,unmapped_count:0};
const m=(value:number,unit:string)=>({value,unit,validity:"known" as const,observed_at:1000});
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"set_output":true},axes:{z:m(12,"mm")},configured_axes:{Z:"z"},outputs:{fan0:m(35,"percent")},temperatures:{nozzle:m(30,"celsius")},targets:{nozzle:m(45,"celsius")},alarms:[],job:{state:"idle"},interface_profile:profile,probe:"open"};
const cases=[["universal-small","output-setpoint.yaml",240,240,"round"],["universal-small","output-setpoint.yaml",256,144,"rect"],["universal-small","output-setpoint.yaml",640,172,"rect"],["universal-small","output-setpoint.yaml",320,240,"rect"],["universal-small","output-setpoint.yaml",360,360,"round"],["universal-large","output-setpoint.yaml",800,480,"rect"],["universal-large","output-setpoint.yaml",1280,720,"rect"],["cnc","shared/machine-v1/common/output-setpoint.yaml",240,240,"round"],["cnc","shared/machine-v1/common/output-setpoint.yaml",640,172,"rect"],["cnc","shared/machine-v1/common/output-setpoint.yaml",800,480,"rect"]] as const;


const results:unknown[]=[],errors:unknown[]=[];
for(const [family,path,width,height,shape] of cases.filter(c=>c[0]!=="cnc"))for(const output of ["bed","spindle","spindle-normalized"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:{...snap,interface_profile:{...profile,spindle_unit:output==="spindle-normalized"?"normalized":"rpm"}}});
  const read=driver.send({kind:"start",interface_id:family,entry_screen:"fixture.yaml"}).find(e=>e.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("Missing fixture entry");
  const fixture=screen("fixture",[{kind:"button",id:"open",text:"Open",events:{activate:[{kind:"navigate",mode:"push",target:path,arguments:{output}}]}}]);
  let v=frame(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes:new TextEncoder().encode(JSON.stringify(fixture))}));
  let unintended=0;
  const inert=(e:readonly CoreEffect[])=>{unintended+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;if(e.some(x=>x.kind==="render"))v=frame(e);return e;};
  const focus=(node_id:string)=>inert(driver.send({kind:"input",event:{kind:"focus",node_id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const open=async()=>{focus("open");const req=inert(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})).find(e=>e.kind==="read_content");if(!req||req.kind!=="read_content")throw Error("Missing setpoint route");inert(await deliver_authored(driver,req));};
  await open();
  const id="operator_"+output.replace("-","_")+"_value";
  const field=()=>v.nodes.find(n=>n.id===id);
  const labels=()=>v.nodes.filter(n=>n.kind==="text"&&/draft|not sent|not applied|requested/i.test(n.text??"")).map(n=>({id:n.id,text:n.text,bounds:n.bounds,clip:n.clip}));
  const apply=()=>v.nodes.filter(n=>n.kind==="button"&&/apply/i.test(n.a11y.label??"")).map(n=>({id:n.id,label:n.a11y.label,enabled:n.interaction.enabled}));
  const initial={value:field()?.value,labels:labels(),apply:apply()};
  if(!field())throw Error("Missing output field "+id);
  focus(id);
  inert(driver.send({kind:"input",event:{kind:"text",text:output==="spindle-normalized"?"0.2":"20",edit_mode:"replace",source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const typed={value:field()?.value,labels:labels(),apply:apply()};
  inert(driver.send({kind:"input",event:{kind:"key",key:"Enter",modifiers:[],pressed:true,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const committed={value:field()?.value,labels:labels(),apply:apply()};
  inert(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  await open();const reopened={value:field()?.value,labels:labels(),apply:apply(),readings:v.nodes.filter(n=>n.kind==="text"&&(/30 (°C|celsius)|35 %|45 (°C|celsius)/.test(n.text??""))).map(n=>({id:n.id,text:n.text,clip:n.clip}))};
  focus(id);
  const editorFocus=field()?{clip:field()!.clip,bounds:field()!.bounds}:null;
  inert(driver.send({kind:"machine_snapshot",snapshot:{...snap,interface_profile:{...profile,...(output==="bed"?{bed_output:"bed2"}:{spindle_output:"spindle1",spindle_unit:output==="spindle-normalized"?"normalized":"rpm"})},timestamp:1001}}));
  const remapped={value:field()?.value,labels:labels(),apply:apply()};
  results.push({family,width,height,shape,output,initial,typed,committed,reopened,editorFocus,remapped,unintended});
 }catch(e){errors.push({family,width,height,output,error:String(e)})}finally{d?.runtime.dispose();}
}
console.log(JSON.stringify({scope:"Exact authored output-setpoint native WASM, synthetic parent selects hotend/fan. Numeric entry, commit, Back/reopen and output remap. Never apply or deliver a machine effect.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),results,errors},null,2));
