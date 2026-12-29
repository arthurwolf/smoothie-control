import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type MachineInterfaceProfile} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/cnc/home.yaml","examples/shared-screens/machine-v1/jobs/file-browser.yaml","examples/interface-sets/cnc/job-review.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[480,480,"rect"],[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
const m={value:12,unit:"mm",validity:"known",observed_at:1000} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:m,y:m,z:{...m,value:2}},machine_axes:{z:{...m,value:3}},work_axes:{z:{...m,value:2}},work_offset:{...m,value:2,unit:""},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}};
for(const family of ["cnc"])for(const [width,height,shape] of sizes)for(const scenario of ["G55","G59.2"])for(const toolCase of ["known","stale"]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});



  const driver=d;
  const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:true,laser:false,plotter:family==="plotter",lathe:family==="lathe",extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};
  const first="/sd/fixture-v1.nc",second="/sd/fixture-v2.nc";
  const active=false;
  const base:MachineSnapshot={...snapshot,machine_state:"Idle",timestamp:1000,interface_profile:profile,tool:{...m,value:3,unit:"index",validity:toolCase},capabilities:{"job.list":true,"job.select":true,"job.start":true},work_offset:{...m,value:scenario==="G55"?2:8,unit:"index"},job:{state:"idle"},job_listing:{entries:[{kind:"unknown",selectable:true,path:first},{kind:"unknown",selectable:true,path:second}],complete:true}};
  driver.send({kind:"machine_snapshot",snapshot:base});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,family,"home.yaml")));
  const requests:unknown[]=[];
  const update=(e:readonly CoreEffect[])=>{requests.push(...e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"));if(e.some(x=>x.kind==="render"))v=frame(e);return e};
  const input=()=>({timestamp:driver.now+1,source:"button" as const,repeat:false});
  const focus=(node_id:string)=>update(driver.send({kind:"input",event:{...input(),kind:"focus",node_id}}));
  const activate=()=>update(driver.send({kind:"input",event:{...input(),kind:"activate"}}));
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button"||n.kind==="text_input"||n.id==="controller_files").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled,keys:n.list_keys,value:n.value}));
  const initial=details(),home=v.screen_instance_id;
  const files=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Files on the controller");if(!files?.interaction.enabled)throw Error("No Files route");
  focus(files.id);const q=activate().find(e=>e.kind==="read_content");if(!q||q.kind!=="read_content")throw Error("Missing Files content");update(await deliver_authored(driver,q));
  const picker=details();
  if(!v.nodes.find(n=>n.id==="controller_files")?.list_keys?.includes(second))throw Error("No fixture entry");
  update(driver.send({kind:"input",event:{...input(),source:"touch",kind:"select_item",node_id:"controller_files",item_key:second}}));
  const inspected=details();const choose=v.nodes.find(n=>n.id==="file_choose");if(!choose?.interaction.enabled)throw Error("Missing active select");
  focus(choose.id);const sel=activate().find(e=>e.kind==="machine_request"&&e.intent.kind==="job_select");
  if(!sel||sel.kind!=="machine_request"||JSON.stringify(sel.intent)!==JSON.stringify({kind:"job_select",path:second}))throw Error("Wrong synthetic selection");
  update(driver.send({kind:"machine_completed",key:sel.key,delivery_state:"acknowledged",result:{ok:true,value:null}}));
  update(driver.send({kind:"machine_snapshot",snapshot:{...base,timestamp:driver.now+1,job:{state:"selected",path:second}}}));const selected=details();
  const back=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Back to files");if(!back?.interaction.enabled)throw Error("Expected Back to files");focus(back.id);activate();
  const review=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Review selected job");if(!review?.interaction.enabled)throw Error("No review");focus(review.id);const qr=activate().find(e=>e.kind==="read_content");
  if(!qr||qr.kind!=="read_content")throw Error("No review route");update(await deliver_authored(driver,qr));const reviewed=details();
  const start=v.nodes.find(n=>n.kind==="button"&&n.a11y.label==="Start selected job");if(!start)throw Error("Missing Start control");
  focus(start.id);const focused=details(),startFocus=v.focus_id;
  records.push({family,width,height,shape,scenario,toolCase,initial,picker,inspected,selected,reviewed,focused,startFocus,startId:start.id,requests,path:qr.path});
 }catch(e){errors.push({family,width,height,toolCase,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual CNC Home files second revision synthetic confirmed selection, review unknown tool and G55/G59.2, Start focus only never activation; no real controller.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
