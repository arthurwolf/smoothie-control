import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url), paths=["examples/interface-sets/universal-large/home.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(), records:unknown[]=[], errors:unknown[]=[];
const sizes=[[1024,600,"rect"],[1280,720,"rect"],[800,480,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
for(const [width,height,shape] of sizes)for(const mode of ["unknown","idle","running-empty","stale","valid-zero","valid","wrong-unit"]){let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
const m={value:0,unit:"percent",validity:"known",observed_at:1000} as const;
const job:MachineSnapshot["job"]=mode==="unknown"?{state:"unknown"}:mode==="idle"?{state:"idle"}:mode==="running-empty"?{state:"running"}:mode==="stale"?{state:"running",percent:{...m,value:45,validity:"stale"},reported_name:"fixture.nc"}:mode==="valid-zero"?{state:"running",percent:m,path:"/sd/fixture.nc"}:mode==="valid"?{state:"running",percent:{...m,value:55},path:"/sd/fixture.nc"}:{state:"running",percent:{...m,value:55,unit:"mm"}};
const snap:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job};
const out=d.send({kind:"machine_snapshot",snapshot:snap});const effects=out.filter(e=>["machine_request","setting_write","plugin_request"].includes(e.kind));
const v=frame(await deliver_authored(d,request_controller_screen(d,"universal-large","home.yaml")));records.push({width,height,shape,mode,external:effects,nodes:v.nodes.filter(x=>x.text||x.a11y.label||x.kind==="progress").map(x=>({id:x.id,kind:x.kind,text:x.text,label:x.a11y.label,enabled:x.interaction.enabled,bounds:x.bounds,clip:x.clip}))});
}catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:"Native large universal Home read-only status: unknown, idle, running without file/percentage; stale, valid 0/55%, wrong unit. No controls activated.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
