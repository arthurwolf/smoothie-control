import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const families=["cnc","laser","lathe","marlin","plotter","printer","prusa","smoothie-glcd","universal","universal-small","universal-large"];
const paths=[...families.map(x=>"examples/interface-sets/"+x+"/motion.yaml"),"examples/shared-screens/machine-v1/common/motion.yaml","examples/shared-screens/machine-v1/common/motion-alt.yaml","examples/shared-screens/machine-v1/motion/jog-axis.yaml","examples/interface-sets/lathe/jog-axis.yaml","examples/interface-sets/universal-small/jog-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const ids=JSON.parse(readFileSync(new URL("m180-route-ids.json",root),"utf8")) as Record<string,Record<string,string[]>>;
const routeIds=(key:string)=>new Set(Object.values(ids).flatMap(x=>x[key]??[]));
const axis={value:12,unit:"mm",observed_at:1000,validity:"known"} as const;
for(const family of families)for(const scenario of ["full","missing_x"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width:800,height:480}});const driver=d;
  const printer=["printer","prusa","marlin","smoothie-glcd"].includes(family);
  const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer,cnc:!printer&&family!=="lathe"&&family!=="laser"&&family!=="plotter",laser:family==="laser",plotter:family==="plotter",lathe:family==="lathe",extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};
  const expectedAxis=scenario==="full"?"x":family==="lathe"?"z":"y";
  const axes=scenario==="full"?{x:axis,y:axis,z:axis}:{y:axis,z:axis};
  const configured_axes=scenario==="full"?{X:"x",Y:"y",Z:"z"}:{Y:"y",Z:"z"};
  const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes,configured_axes,outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile};
  driver.send({kind:"machine_snapshot",snapshot});let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,"motion.yaml")));
  const caller=v.screen_instance_id;let unexpected=0;
  const update=(e:readonly CoreEffect[])=>{unexpected+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;if(e.some(x=>x.kind==="render"))v=frame(e);return e;};
  const focus=(node_id:string)=>update(driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",repeat:false,timestamp:driver.now+1}}));
  const activate=()=>update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}));
  const nav=(key:string,label:string)=>v.nodes.find(n=>routeIds(key).has(n.id)&&n.kind==="button"&&n.a11y.label===label);
  const field=()=>v.nodes.filter(n=>n.kind==="number_input").map(n=>({id:n.id,label:n.a11y.label,clip:n.clip}));
  const open=async(id:string)=>{focus(id);const req=activate().find(e=>e.kind==="read_content");if(!req||req.kind!=="read_content")throw Error("Missing route "+id);update(await deliver_authored(driver,req));return req.path;};
  const back=()=>update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  const shortcut=nav("exact","Exact move"), menu=nav(expectedAxis,family==="lathe"?(expectedAxis==="x"?"X · Radial":"Z · Longitudinal"):"Jog "+expectedAxis.toUpperCase());
  if(!shortcut||!menu){records.push({family,scenario,expectedAxis,shortcut:shortcut?.id,menu:menu?.id,reason:"authored shortcut or menu unavailable in selected variant",menu_candidates:v.nodes.filter(n=>routeIds(expectedAxis).has(n.id)).map(n=>({id:n.id,text:n.text,label:n.a11y.label,kind:n.kind})),unexpected});continue;}
  const directPath=await open(shortcut.id),directFields=field();
  back();const directReturn={same:v.screen_instance_id===caller,focus:v.focus_id};
  const menuPath=await open(menu.id);
  const mode=v.nodes.find(n=>n.id==="jog_distance_mode");if(!mode)throw Error("Menu has no distance toggle");
  focus(mode.id);activate();const menuFields=field();
  back();const menuReturn={same:v.screen_instance_id===caller,focus:v.focus_id};
  records.push({family,scenario,expectedAxis,shortcut:shortcut.id,menu:menu.id,directPath,menuPath,directFields,menuFields,directReturn,menuReturn,unexpected});
 }catch(e){errors.push({family,scenario,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Exact authored all eleven family motion screens; direct Exact shortcut versus same axis menu and mode toggle, distinct caller focus restoration. Synthetic native WASM only. No movement activation.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
