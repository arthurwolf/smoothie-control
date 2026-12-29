import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type MachineInterfaceProfile} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url),family="universal-small";
const paths=["home","operation-center","print-preflight","milling-preflight","laser-preflight","drawing-preflight","turning-preflight"].map(x=>"examples/interface-sets/"+family+"/"+x+".yaml").concat(["packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"]);
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[256,144,"rect"],[320,240,"rect"],[640,172,"rect"],[360,360,"round"],[480,480,"rect"]] as const;
const scenarios=[["printer"],["cnc"],["laser"],["plotter"],["lathe"],["printer","cnc","laser"],["cnc","laser"],[],["unknown"]] as const;
const labels={printer:"Printing",cnc:"Milling / routing",laser:"Laser",plotter:"Plotting",lathe:"Turning"},routes={printer:"print-preflight.yaml",cnc:"milling-preflight.yaml",laser:"laser-preflight.yaml",plotter:"drawing-preflight.yaml",lathe:"turning-preflight.yaml"};
for(const [width,height,shape] of sizes)for(const scenario of scenarios)for(const timing of ["early","late"]){
let d:Driver|undefined;
try {
 d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
 const driver=d;let external=0;
 function local(e:readonly CoreEffect[]){external+=e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)).length;return e}
 function snap(ready:boolean):MachineSnapshot{
 const profile:MachineInterfaceProfile={status:ready?"ready":"unknown",source:"fixture",printer:ready&&scenario.includes("printer" as never),cnc:ready&&scenario.includes("cnc" as never),laser:ready&&scenario.includes("laser" as never),plotter:ready&&scenario.includes("plotter" as never),lathe:ready&&scenario.includes("lathe" as never),extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:"",bed_output:"",fan_output:"",spindle_output:"",hotend_unit:"",bed_unit:"",fan_unit:"",spindle_unit:"",tool_count:0,unmapped_count:0};
 return {session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:ready?2000:1000,capabilities:{},axes:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:profile};
 }
 async function arrive(e:readonly CoreEffect[],expected:string){const r=local(e).find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"||r.path!==expected)throw Error("expected "+expected+" got "+JSON.stringify(r));const bytes=await Bun.file(new URL("examples/interface-sets/"+family+"/"+r.path,root)).bytes();return frame(local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes})))}
 const input=()=>({source:"button" as const,timestamp:driver.now+1,repeat:false});
 const focus=(id:string)=>frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:id,...input()}})));
 const activate=()=>local(driver.send({kind:"input",event:{kind:"activate",...input()}}));
 const back=()=>frame(local(driver.send({kind:"input",event:{kind:"back",...input()}})));
 const task=(v:ReturnType<typeof frame>)=>v.nodes.find(x=>x.kind==="button"&&x.text==="Tasks"&&x.interaction.enabled);
 const ready=!scenario.includes("unknown" as never);
 driver.send({kind:"machine_snapshot",snapshot:snap(timing==="early"&&ready)});
 const home=await arrive(driver.send({kind:"start",interface_id:family,entry_screen:"home.yaml"}),"home.yaml");
 const n=task(home);if(!n)throw Error("initial Tasks missing "+JSON.stringify(home.nodes.filter(x=>x.kind==="button").map(x=>[x.id,x.text,x.interaction.enabled])));
 const first=focus(n.id);if(first.focus_id!==n.id)throw Error("initial focus wrong");
 const updated=timing==="late"?frame(local(driver.send({kind:"machine_snapshot",snapshot:snap(ready)}))):first;
 const after=task(updated);if(!after||after.id!==n.id||updated.focus_id!==n.id)throw Error("task/focus moved after discovery "+JSON.stringify({before:n.id,after:after?.id,focus:updated.focus_id,buttons:updated.nodes.filter(x=>x.kind==="button").map(x=>[x.id,x.text,x.interaction.enabled])}));
 const expected=ready&&scenario.length===1?routes[scenario[0] as keyof typeof routes]:"operation-center.yaml";
 const dest=await arrive(activate(),expected);
 const visible=dest.nodes.filter(x=>x.kind==="button"&&x.interaction.enabled).map(x=>({id:x.id,text:x.text,label:x.a11y.label,bounds:x.bounds,clip:x.clip}));
 const choices=visible.filter(x=>Object.values(labels).includes(x.text as never));
 if(expected==="operation-center.yaml"){
 const want=ready?scenario.map(x=>labels[x as keyof typeof labels]).sort():[];
 const actual=choices.map(x=>x.text).sort();if(JSON.stringify(want)!==JSON.stringify(actual))throw Error("choices "+JSON.stringify({want,actual}));
 for(const op of ready?scenario:[]){const q=choices.find(x=>x.text===labels[op as keyof typeof labels]);if(!q)throw Error("missing "+op);const f=focus(q.id);if(f.focus_id!==q.id)throw Error("choice focus "+op);await arrive(activate(),routes[op as keyof typeof routes]);const returned=back();if(returned.focus_id!==q.id)throw Error("choice focus on Back "+op+" "+returned.focus_id);}
 }
 const restored=back();if(restored.screen_instance_id!==home.screen_instance_id||restored.focus_id!==n.id)throw Error("home Back failed "+restored.focus_id);
 if(external)throw Error("external effects "+external);
 records.push({width,height,shape,scenario,timing,expected,task:{id:n.id,bounds:n.bounds,clip:n.clip,after:{bounds:after.bounds,clip:after.clip}},choices,external});
}catch(e){errors.push({width,height,shape,scenario,timing,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Current exact universal-small Home Tasks, late discovery, single/two/three/empty/unknown operation routing, Back restores focus. No action execution.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
