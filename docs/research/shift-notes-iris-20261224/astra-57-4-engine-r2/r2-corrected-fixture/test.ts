import {create_runtime,decode_theme} from "/media/arthur/tmp/iris-control-astra58-r27-local-renderer-20261227/source/packages/core/src/index.ts";
import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from "/media/arthur/tmp/iris-control-astra58-r27-local-renderer-20261227/source/packages/contracts/src/index.ts";
const base=await Bun.file("/media/arthur/tmp/iris-control-astra58-r27-bigram-capture-input-20261227/fixture/CASES-R2.json").json();
const path="shared/machine-v1/diagnostics/overview.yaml",root="/home/arthur/dev/smoothieware/smoothie-control";
const theme=decode_theme(new Uint8Array(await Bun.file(root+"/themes/material-dark.yaml").arrayBuffer()),DEFAULT_LIMITS);if(!theme.ok)throw Error("theme");
const rows:any[]=[],alarmRows:any[]=[];
const choices=[["null",null,"Waiting for status"],["missing",undefined,"Waiting for status"],["empty","","Waiting for status"],["titlecase","Unknown","Waiting for status"],["lowercase","unknown","Waiting for status"],["uppercase","UNKNOWN","Waiting for status"],["idle","Idle","Idle"],["hold","Hold","Hold"],["run","Run","Run"],["unknown-prefix","UnknownMode","UnknownMode"]] as const;
function need(v:unknown,m:string){if(!v)throw Error(m)}
function safe(x:any){if(!x.ok)throw Error(JSON.stringify(x.error));if(x.value.some((e:any)=>!["read_content","render","request_completed"].includes(e.kind)))throw Error("Nonpassive effect");return x.value}
for(const [name,width,height,shape,id] of [["wide",800,480,"rect","n6"],["compact",256,144,"rect","n5"],["round",240,240,"round","n6"]] as const){
 const paired:any={};
 for(const side of ["before","candidate"]){
  const rt=create_runtime({viewport:{width,height,shape,orientation:"landscape",density:1,scale:1,safe_insets:{top:0,right:0,bottom:0,left:0}},theme:theme.value,controls:"cross",limits:DEFAULT_LIMITS,capabilities:{},registry:COMPONENT_REGISTRY,measurement_port:{measure_text:(req:any)=>({ok:true,value:{width:req.text.length*8,height:16,baseline:12}}),measure_asset:()=>({ok:true,value:{width:32,height:32}})}});
  if(!rt.ok)throw Error(JSON.stringify(rt.error));const r=rt.value;let now=1;
  try{
   const read=safe(r.dispatch({kind:"start",interface_id:"fixture",entry_screen:path,now_ms:now++})).find((e:any)=>e.kind==="read_content");need(read?.path===path,"wrong source read");
   const initial=safe(r.dispatch({kind:"content_loaded",path,key:read.key,bytes:new Uint8Array(await Bun.file(import.meta.dir+"/"+side+".yaml").arrayBuffer()),now_ms:now++})).find((e:any)=>e.kind==="render")?.frame;
   need(initial,"missing initial native frame");
   for(const [caseName,state,expected] of choices){
    const machine=structuredClone(base.fixtures[0].snapshot.machine);if(state===undefined)delete machine.machine_state;else machine.machine_state=state;machine.timestamp=1000+now;machine.status_observed_at=1000+now;
    const f=safe(r.dispatch({kind:"machine_snapshot",snapshot:machine,now_ms:now++})).find((e:any)=>e.kind==="render")?.frame;need(f,"no native frame");
    const n=f.nodes.find((n:any)=>n.id===id&&n.kind==="text");need(n,"wrong text node");
    if(side==="candidate")need(n.text===expected,"wrong actual state display "+name+"/"+state+" "+n.text);
    // Do not compare pixel geometry here; compare the action/readout identities of all other nodes.
    const other=f.nodes.filter((x:any)=>x.id!==id).map((x:any)=>({id:x.id,kind:x.kind,text:x.text,interaction:x.interaction}));
    if(side==="before")paired[caseName]=other;
    else need(JSON.stringify(other)===JSON.stringify(paired[caseName]),"Other state/action readout changed "+name+"/"+state);
    rows.push({name,side,case:caseName,state:state===undefined?"<absent>":state,display:n.text,clip:n.clip,bounds:n.bounds});
   }
   // Alarm has its genuine global overlay and is intentionally not an overview-heading expectation.
   // Observe it through the same synthetic passive snapshot, last so no overlay is dismissed.
   const alarm=structuredClone(base.fixtures[0].snapshot.machine);alarm.machine_state="Alarm: fixture";alarm.timestamp=1000+now;alarm.status_observed_at=1000+now;
   const overlay=safe(r.dispatch({kind:"machine_snapshot",snapshot:alarm,now_ms:now++})).find((e:any)=>e.kind==="render")?.frame;
   need(overlay,"no actual alarm render");
   need(overlay.nodes.some((n:any)=>n.id==="~alarm.panel"),"Existing global alarm panel absent");
   need(!overlay.nodes.some((n:any)=>n.id===id&&n.kind==="text"),"Unexpected ordinary heading under global alarm");
   const exactNodes=overlay.nodes;
   if(side==="before")paired["alarm-overlay"]=exactNodes;
   else need(JSON.stringify(exactNodes)===JSON.stringify(paired["alarm-overlay"]),"Global alarm overlay changed "+name);
   alarmRows.push({name,side,alarmPanel:true,underlyingHeadingAbsent:true,nodes:exactNodes});
  }finally{r.dispose()}
 }
}
need(rows.length===60&&alarmRows.length===6,"Wrong normal or global alarm row count");
console.log(JSON.stringify({actual_native_frame:true,rows,alarmRows,limitation:"Synthetic passive snapshots only, deterministic measurement, no browser, no physical device, no refresh or control action."},null,2));
