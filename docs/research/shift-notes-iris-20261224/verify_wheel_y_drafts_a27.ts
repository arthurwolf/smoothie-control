import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const families=["cnc","laser","marlin","plotter","printer","prusa","smoothie-glcd","universal","universal-small","universal-large"];
const paths=[...families.map(x=>"examples/interface-sets/"+x+"/motion.yaml"),"examples/shared-screens/machine-v1/common/motion.yaml","examples/shared-screens/machine-v1/common/motion-alt.yaml","examples/shared-screens/machine-v1/motion/jog-axis.yaml","examples/interface-sets/lathe/jog-axis.yaml","examples/interface-sets/universal-small/jog-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const axis={value:12,unit:"mm",observed_at:1000,validity:"known"} as const;
for(const family of families)for(const [width,height] of [[800,480],[560,440]] as const)for(const amount of ["3","-1.25","0"]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height}});const driver=d;
  const printer=["printer","prusa","marlin","smoothie-glcd"].includes(family);
  const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer,cnc:!printer&&family!=="lathe"&&family!=="laser"&&family!=="plotter",laser:family==="laser",plotter:family==="plotter",lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};
  const axes={x:axis,y:{...axis,value:10},z:axis},configured_axes={X:"x",Y:"y",Z:"z"};
  const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes,configured_axes,outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile};
  driver.send({kind:"machine_snapshot",snapshot});let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,"motion.yaml")));
  const caller=v.screen_instance_id;let unexpected=0;
  const update=(e:readonly CoreEffect[])=>{unexpected+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;if(e.some(x=>x.kind==="render"))v=frame(e);return e;};
  const focus=(node_id:string)=>update(driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",repeat:false,timestamp:driver.now+1}}));
  const activate=()=>update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));

  const details=()=>v.nodes.filter(n=>n.kind==="button"||n.kind==="number_input"||n.kind==="text").map(n=>({id:n.id,label:n.a11y.label,text:n.text,value:n.value,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const first=v.nodes.find(n=>n.a11y.label==="Encoder jogs the first axis"),second=v.nodes.find(n=>n.a11y.label==="Encoder jogs the second axis");
  if(!first||!second||!second.interaction.enabled)throw Error("No second-axis selector");
  const initial={first:first.text,second:second.text};
  focus(second.id);activate();
  const selected={first:v.nodes.find(n=>n.id===first.id)?.text,second:v.nodes.find(n=>n.id===second.id)?.text};
  const shortcut=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Exact move");if(!shortcut?.interaction.enabled)throw Error("No Exact move");
  focus(shortcut.id);const req=activate().find(e=>e.kind==="read_content");if(!req||req.kind!=="read_content")throw Error("No Exact route");update(await deliver_authored(driver,req));
  const exact=details(),field=v.nodes.find(n=>n.a11y.label==="Y signed distance (mm)"),move=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Move by distance"),reference=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Reference Y");
  const returnedAxis=field?.a11y.label;
  if(!field||!move)throw Error("Missing exact Y controls");
  focus(field.id);const focused=details().find(n=>n.id===field.id),moveEnabled=move.interaction.enabled;
  update(driver.send({kind:"input",event:{kind:"text",text:amount,edit_mode:"replace",source:"keyboard",timestamp:driver.now+1,repeat:false}}));const typed=details();
  update(driver.send({kind:"input",event:{kind:"key",key:"Enter",modifiers:[],pressed:true,source:"keyboard",timestamp:driver.now+1,repeat:false}}));const committed=details();
  update(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:driver.now+1,machine_state:"Run",job:{state:"running"}}}));const busy=details();
  update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  records.push({family,width,height,amount,initial,selected,exact,returnedAxis,focused,moveEnabled,typed,committed,busy,fieldId:field.id,moveId:move.id,callerReturn:v.screen_instance_id===caller,focus:v.focus_id,shortcut:shortcut.id,unexpected});
 }catch(e){errors.push({family,width,height,amount,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Wheel Y selector before Exact shortcut, replace zero with 3/-1.25/0 and Enter, passive busy guard; no move activation or machine request.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
