import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/printer/home.yaml","examples/interface-sets/printer/print-preflight.yaml","examples/interface-sets/printer/filament.yaml","examples/shared-screens/machine-v1/common/filament.yaml","examples/shared-screens/machine-v1/outputs/with-extruder/heater-presets.yaml","examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[480,480,"rect"],[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:true,cnc:false,laser:false,plotter:false,lathe:false,extruder:true,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"hotend_1",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"celsius",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:1,unmapped_count:0};
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{set_output:true,jog:true,"jog.extruder":false},axes:{x:m,y:m,z:m},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{hotend_1:{...m,value:22,unit:"celsius"},hotend_2:{...m,value:80,unit:"celsius"}},targets:{hotend_1:{...m,value:0,unit:"celsius"},hotend_2:{...m,value:175,unit:"celsius"}},alarms:[],job:{state:"idle"},interface_profile:profile};
for(const [width,height,shape] of sizes)for(const scenario of ["single","dual"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:{...snap,interface_profile:{...profile,hotend_output:scenario==="single"?"hotend_1":"hotend_2",tool_count:scenario==="single"?1:2}}});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,"printer","home.yaml")));const homeId=v.screen_instance_id;
  let effects=0;
  const update=(e:readonly CoreEffect[])=>{effects+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;if(e.some(x=>x.kind==="render"))v=frame(e);return e};
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button"||n.kind==="numeric_input"||n.kind==="number_input"||n.id.includes("value")).map(n=>({id:n.id,label:n.a11y.label,text:n.text,value:n.value,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const open=async(label:string)=>{
   const n=v.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);
   if(!n?.interaction.enabled)throw Error("No enabled "+label);
   update(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
   const q=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})).find(e=>e.kind==="read_content");
   if(!q||q.kind!=="read_content")throw Error("No route for "+label);update(await deliver_authored(driver,q));return {id:n.id,path:q.path};
  };
  const home=details(),prepare=await open("Prepare"),preflight=details(),enclosure=await open("Filament"),status=details();
  const hotend=await open("Hotend controls"),presets=details(),numeric=await open("Numeric setpoint"),blank=details();
  const field=v.nodes.find(n=>n.id==="operator_hotend_value");if(!field)throw Error("No hotend draft field");
  const candidates=v.nodes.filter(n=>n.kind==="button"&&n.interaction.enabled).map(n=>({id:n.id,text:n.text,label:n.a11y.label}));
  const add=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="+ 5");if(!add?.interaction.enabled)throw Error("Missing exact local draft step");
  update(driver.send({kind:"input",event:{kind:"focus",node_id:add.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));
  const edited=details();
  const apply=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Apply setpoint");if(!apply?.interaction.enabled)throw Error("Apply not enabled after local edit");
  update(driver.send({kind:"input",event:{kind:"focus",node_id:apply.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const focused=details(),focusedId=v.focus_id;
  update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  const restored=details();
  records.push({width,height,shape,scenario,home,prepare,preflight,enclosure,status,hotend,presets,numeric,blank,candidates,edited,focused,focusedId,applyId:apply.id,restored,effects});
 }catch(e){errors.push({width,height,shape,scenario,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual printer Home/Prepare/Filament/Hotend/Numeric setpoint, passive blank editor; no heat, apply, or machine effects.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
