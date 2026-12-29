// N/Y2: actual dashboard readouts across configured and absent hardware, no machine command.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type MachineInterfaceProfile} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal-large/home.yaml","examples/interface-sets/universal-small/home.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts","native/core/src/content_encode.cpp"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[["universal-large",1280,720,"rect"],["universal-large",1024,600,"rect"],["universal-large",800,480,"rect"],["universal-large",600,400,"rect"],["universal-small",480,480,"rect"],["universal-small",320,240,"rect"],["universal-small",640,172,"rect"],["universal-small",360,360,"round"],["universal-small",240,240,"round"]] as const;
const profile:MachineInterfaceProfile={status:"ready",source:"fixture",printer:false,cnc:true,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"rpm",tool_count:0,unmapped_count:0};
const value=(value:number,unit:string)=>({value,unit,validity:"known" as const,observed_at:1000});
const base:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes:{x:value(1,"mm"),y:value(2,"mm"),z:value(3,"mm")},configured_axes:{X:"x",Y:"y",Z:"z"},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile};
for(const [family,width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;driver.send({kind:"machine_snapshot",snapshot:base});
  const read=driver.send({kind:"start",interface_id:family,entry_screen:"home.yaml"}).find(e=>e.kind==="read_content");
  if(!read||read.kind!=="read_content")throw Error("No home route");
  const init=await deliver_authored(driver,read);
  const states=[
   ["absent",base,false,false],
   ["absent-stale-observation",{...base,axes:{...base.axes,a:value(99,"degree")},spindle:{speed:value(500,"rpm")}},false,false],
   ["mapped-late",{...base,configured_axes:{...base.configured_axes,A:"a"},interface_profile:{...profile,spindle:true,spindle_output:"s0"}},true,true],
   ["mapped-known",{...base,configured_axes:{...base.configured_axes,A:"a"},axes:{...base.axes,a:value(12,"degree")},interface_profile:{...profile,spindle:true,spindle_output:"s0"},spindle:{speed:value(1000,"rpm")}},true,true],
  ] as const;
  for(const [index,[name,snapshot,expectA,expectSpindle]] of states.entries()){
   const e=index===0?init:driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:1001+index}});
   const f=frame(e);
   const readings=f.nodes.filter(n=>n.kind==="text");
   const a=readings.filter(n=>n.text==="A position"||n.text==="A");
   const spindle=readings.filter(n=>n.text==="Spindle");
   const values=readings.filter(n=>n.text?.includes("rpm")||n.text?.includes("12 °")||n.text==="No reading"||n.text==="—").map(n=>({id:n.id,text:n.text}));
   const requests=e.filter(x=>x.kind==="machine_request"||x.kind==="setting_write").length;
   // Compact designs may intentionally omit readouts entirely; record mapped absence separately rather than false pass.
   records.push({family,size:[width,height],shape,name,expectA,expectSpindle,a:a.map(n=>({id:n.id,text:n.text,clip:n.clip})),spindle:spindle.map(n=>({id:n.id,text:n.text,clip:n.clip})),values,requests,passed:!!a.length===expectA&&!!spindle.length===expectSpindle&&requests===0});
  }
 }catch(e){errors.push({family,size:[width,height],shape,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Actual authored Home, synthetic presence and reported readings, existing engine; no pixel/hardware evidence; compact intentional omission remains separate",expectedCases:sizes.length*4,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==sizes.length*4||rr.some(r=>!r.passed))process.exitCode=1;
