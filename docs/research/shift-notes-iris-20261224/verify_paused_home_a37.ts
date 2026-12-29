import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["home","paused","printing","stop-confirm"].map(x=>"demos/3d-printer/"+x+".yaml").concat(["packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"]);
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1100,420,"rect"],[1800,600,"rect"],[1800,900,"rect"],[3000,1200,"rect"],[640,480,"rect"],[300,240,"rect"],[360,360,"round"],[640,172,"rect"],[240,240,"round"]] as const;
for(const [width,height,shape] of sizes) for(const progress of [0,50]) {
let d:Driver|undefined;
try {
d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape}});
const driver=d; let unintended=0; const steps:unknown[]=[];
function local(e:readonly CoreEffect[]){unintended+=e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)).length;return e}
async function arrive(e:readonly CoreEffect[],expected:string){const r=local(e).find(x=>x.kind==="read_content");if(!r||r.kind!=="read_content"||r.path!==expected)throw Error("route expected "+expected+" got "+JSON.stringify(r));return frame(local(driver.send({kind:"content_loaded",path:r.path,key:r.key,bytes:await Bun.file(new URL("demos/3d-printer/"+r.path,root)).bytes()})))}
function press(v:RenderFrame,label:RegExp){const n=v.nodes.find(x=>x.kind==="button"&&x.interaction.enabled&&(label.test(x.text??"")||label.test(x.a11y.label??"")));if(!n)throw Error("missing "+label+" controls "+JSON.stringify(v.nodes.filter(x=>x.kind==="button").map(x=>[x.id,x.text,x.a11y.label,x.interaction.enabled]))); const f=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:n.id,source:"button",timestamp:driver.now+1,repeat:false}})));const p=f.nodes.find(x=>x.id===n.id);if(f.focus_id!==n.id||!p)throw Error("focus "+n.id+" "+f.focus_id);steps.push({id:n.id,text:n.text,label:n.a11y.label,initial:{bounds:n.bounds,clip:n.clip},focused:{bounds:p.bounds,clip:p.clip}});return local(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}))}
driver.load(screen("origin",[],{session_defaults:{demo_print:"running",filename:"Bracket",progress}}));
const a=await arrive(driver.send({kind:"navigate",target:"printing.yaml",mode:"push"}),"printing.yaml");
const b=await arrive(press(a,/^Pause$/),"paused.yaml");
const c=await arrive(press(b,/^Stop(?: print)?[.…]*$/),"stop-confirm.yaml");
const e=await arrive(press(c,/^Stay paused$/),"paused.yaml");
const h=await arrive(press(e,/^(Back|Home)$/),"home.yaml");
if(!h.nodes.some(x=>x.text?.includes("Bracket paused")))throw Error("Home loses paused filename");
const p=await arrive(press(h,/^(Paused|Return to paused print)$/),"paused.yaml");
const summary=p.nodes.find(x=>x.text?.includes("Bracket")&&x.text?.includes(progress+" %"));
if(!summary)throw Error("Paused filename/progress missing "+JSON.stringify(p.nodes.filter(x=>x.text).map(x=>x.text)));
if(unintended)throw Error("unexpected external effects "+unintended);
records.push({width,height,shape,progress,steps,summary:{text:summary.text,bounds:summary.bounds,clip:summary.clip},unintended});
}catch(e){errors.push({width,height,shape,progress,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Current exact native WASM simulated printing→Pause→Stop review→Stay paused→Home→paused, no resume/hardware",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
