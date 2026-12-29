// M094: replay authored shared settings destination; no hardware IO or native desktop.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/device-v1/responsive/display-settings.yaml","packages/core/generated/engine.mjs","packages/core/generated/engine.source-sha256","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const o:Record<string,string>={};for(const p of paths)o[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return o;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
for(const [width,height,shape] of [[1280,720,"rect"],[800,480,"rect"],[480,480,"rect"],[320,240,"rect"],[256,144,"rect"],[172,640,"rect"],[640,172,"rect"],[360,360,"round"],[240,240,"round"]] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const entry=d.send({kind:"start",interface_id:"universal-small",entry_screen:"shared/device-v1/responsive/display-settings.yaml"}).find(x=>x.kind==="read_content");
  if(!entry||entry.kind!=="read_content")throw Error("No authored route request");
  const effects=await deliver_authored(d,entry),v=frame(effects);
  const title=v.nodes.find(n=>n.id==="shared_title");
  const unexpected=effects.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"||x.kind==="read_content").map(x=>x.kind);
  const visible=!!title&&title.clip.width>0&&title.clip.height>0;
  const includesSound=!!title?.text&&/sound/i.test(title.text);
  records.push({size:[width,height],shape,title:title?.text,a11y:title?.a11y.label,bounds:title?.bounds,clip:title?.clip,visible,includesSound,unexpected,passed:visible&&includesSound&&unexpected.length===0});
 }catch(e){errors.push({size:[width,height],shape,error:String(e)})}finally{d?.runtime.dispose()}
}
const rr=records as {passed:boolean}[],stable=JSON.stringify(await hashes())===JSON.stringify(before);
console.log(JSON.stringify({scope:"Actual authored shared Display settings destination; existing compiled native Wasm, synthetic no host effect delivery. Text and clip bounds, not pixel evidence.",runtime:process.version,expectedCases:9,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));
if(!stable||errors.length||rr.length!==9||rr.some(r=>!r.passed))process.exitCode=1;
