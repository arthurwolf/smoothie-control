import {create_runtime,decode_theme} from "/media/arthur/tmp/iris-control-astra58-r27-local-renderer-20261227/source/packages/core/src/index.ts";
import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from "/media/arthur/tmp/iris-control-astra58-r27-local-renderer-20261227/source/packages/contracts/src/index.ts";
const root="/home/arthur/dev/smoothieware/smoothie-control",path="shared/machine-v1/information/live-job-time.yaml";
const base=await Bun.file("/media/arthur/tmp/iris-control-astra58-r27-bigram-capture-input-20261227/fixture/CASES-R2.json").json();
const theme=decode_theme(new Uint8Array(await Bun.file(root+"/themes/material-dark.yaml").arrayBuffer()),DEFAULT_LIMITS);if(!theme.ok)throw Error("theme");
const known=(value:number,unit?:string)=>({validity:"known",value,...(unit===undefined?{}:{unit}),observed_at:1000});
const second=(n:number)=>known(n,"second");
const cases=[
 {name:"running-valid",state:"running",elapsed:second(0),remaining:second(65),e:"0m 00s",r:"1m 05s",widget:true},
 {name:"paused-hour",state:"paused",elapsed:second(3600),remaining:second(0),e:"60m 00s",r:"0m 00s",widget:false},
 {name:"wrong-unit",state:"paused",elapsed:known(5,"byte"),remaining:second(65),e:"No reading",r:"1m 05s",widget:false},
 {name:"missing-unit",state:"paused",elapsed:known(5),remaining:second(65),e:"No reading",r:"1m 05s",widget:false},
 {name:"negative",state:"running",elapsed:second(-1),remaining:second(65),e:"No reading",r:"1m 05s",widget:false},
 {name:"stale",state:"paused",elapsed:{...second(60),validity:"stale"},remaining:second(0),e:"Stale",r:"0m 00s",widget:false},
 {name:"missing",state:"stopped",elapsed:undefined,remaining:second(65),e:"No reading",r:"1m 05s",widget:false},
 {name:"invalid-remaining",state:"running",elapsed:second(65),remaining:known(4,"byte"),e:"1m 05s",r:"No reading",widget:false}
];
const rows:any[]=[];
function need(v:unknown,m:string){if(!v)throw Error(m)}
function safe(x:any){if(!x.ok)throw Error(JSON.stringify(x.error));if(x.value.some((e:any)=>!["read_content","render","request_completed"].includes(e.kind)))throw Error("Nonpassive effect");return x.value}
for(const [preset,w,h,ids] of [["wide",800,480,["n9","n12"]],["compact",256,144,["n8","n11"]]] as const)
for(const side of ["before","candidate"]){
 const rt=create_runtime({viewport:{width:w,height:h,shape:"rect",orientation:"landscape",density:1,scale:1,safe_insets:{top:0,right:0,bottom:0,left:0}},theme:theme.value,controls:"cross",limits:DEFAULT_LIMITS,capabilities:{},registry:COMPONENT_REGISTRY,measurement_port:{measure_text:(req:any)=>({ok:true,value:{width:req.text.length*8,height:16,baseline:12}}),measure_asset:()=>({ok:true,value:{width:32,height:32}})}});
 if(!rt.ok)throw Error(JSON.stringify(rt.error));const r=rt.value;let now=1;
 try{
  const read=safe(r.dispatch({kind:"start",interface_id:"fixture",entry_screen:path,now_ms:now++})).find((e:any)=>e.kind==="read_content");need(read?.path===path,"wrong source read");
  safe(r.dispatch({kind:"content_loaded",path,key:read.key,bytes:new Uint8Array(await Bun.file(import.meta.dir+"/"+side+".yaml").arrayBuffer()),now_ms:now++}));
  for(const c of cases){
   const machine=structuredClone(base.fixtures[0].snapshot.machine);machine.job={state:c.state,path:"synthetic-view-only",elapsed_s:c.elapsed,remaining_s:c.remaining};machine.timestamp=1000+now;machine.status_observed_at=1000+now;
   const f=safe(r.dispatch({kind:"machine_snapshot",snapshot:machine,now_ms:now++})).find((e:any)=>e.kind==="render")?.frame;need(f,"no native frame");
   const widget=!!f.nodes.find((n:any)=>n.id==="job_countdown");
   const values=ids.map(id=>f.nodes.find((n:any)=>n.id===id)?.text??null);
   const expectedWidget=preset==="wide"&&c.widget;
   need(widget===expectedWidget,"unchanged countdown predicate "+side+"/"+preset+"/"+c.name);
   if(widget)need(values.every(v=>v===null),"duplicate time cards");
   else if(side==="candidate")need(values[0]===c.e&&values[1]===c.r,"invalid fallback "+preset+"/"+c.name+" "+JSON.stringify(values));
   rows.push({side,preset,case:c.name,widget,values});
  }
 }finally{r.dispose()}
}
need(rows.length===32,"Wrong row count");
console.log(JSON.stringify({actual_native_frame:true,rows,limitation:"Synthetic read-only observations, deterministic measurement, not browser or actual machine."},null,2));
