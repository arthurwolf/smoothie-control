import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,authored_screen_bytes,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/printer/home.yaml","examples/interface-sets/printer/print-preflight.yaml","examples/interface-sets/printer/filament.yaml","examples/shared-screens/machine-v1/common/filament.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:true,cnc:false,laser:false,plotter:false,lathe:false,extruder:true,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"hotend_1",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"celsius",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:1,unmapped_count:0};
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true,"jog.extruder":false},axes:{x:m,y:m,z:m},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{hotend_1:{...m,value:22,unit:"celsius"},hotend_2:{...m,value:80,unit:"celsius"}},targets:{hotend_1:{...m,value:0,unit:"celsius"},hotend_2:{...m,value:175,unit:"celsius"}},alarms:[],job:{state:"idle"},interface_profile:profile};
for(const [width,height,shape] of sizes)for(const scenario of ["single","dual","unverified"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:{...snap,capabilities:{jog:true,"jog.extruder":scenario==="unverified","jog.extruder.verified":false},interface_profile:{...profile,hotend_output:scenario==="dual"?"hotend_2":"hotend_1",tool_count:scenario==="dual"?2:1}}});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,"printer","home.yaml")));const homeId=v.screen_instance_id;
  let effects=0;
  const update=(e:readonly CoreEffect[])=>{effects+=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;if(e.some(x=>x.kind==="render"))v=frame(e);return e};
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const open=async(label:string)=>{
   const n=v.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);
   if(!n?.interaction.enabled)throw Error("No enabled "+label);
   update(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
   if(v.focus_id!==n.id)throw Error("Focus did not land "+label);
   const q=update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}})).find(e=>e.kind==="read_content");
   if(!q||q.kind!=="read_content")throw Error("No route for "+label);if(label!=="Filament")update(await deliver_authored(driver,q));
   else{
    let req=q;const candidate=await Bun.file(new URL("./A12-filament-manual-mode-isolated-candidate-v2.yaml",import.meta.url)).bytes();
    for(let hop=0;hop<4;hop++){
     const out=update(driver.send({kind:"content_loaded",key:req.key,path:req.path,bytes:req.path.endsWith("/common/filament.yaml")?candidate:await authored_screen_bytes(req)}));
     const next=out.find(e=>e.kind==="read_content");if(!next||next.kind!=="read_content"||out.some(e=>e.kind==="render"))break;req=next;
    }
   }return {id:n.id,path:q.path};
  };
  const home=details(),prepare=await open("Prepare"),preflight=details(),enclosure=await open("Filament"),status=details();
  const focused=[];
  for(const label of ["Hotend controls","Print flow"]){
   const n=v.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);
   if(!n?.interaction.enabled)throw Error("No "+label);
   update(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
   focused.push({label,actual:v.focus_id,node:details().find(x=>x.id===n.id)});
  }
  update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));
  records.push({width,height,shape,scenario,home,prepare,preflight,enclosure,status,focused,returned:v.screen_instance_id===homeId,effects});
 }catch(e){errors.push({width,height,shape,scenario,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual printer Home/Prepare/Filament, single and dual hotend mappings with distinct reported temperatures/targets. Passive, no feed heat or flow activated.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
