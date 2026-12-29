import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["demos/3d-printer/leveling.yaml","demos/3d-printer/level-point.yaml","demos/3d-printer/mesh.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[800,480,"rect"],[1100,420,"rect"],[1800,600,"rect"],[1800,900,"rect"],[3000,1200,"rect"],[640,480,"rect"],[300,240,"rect"],[360,360,"round"],[640,172,"rect"],[240,240,"round"]] as const;
const candidate=await Bun.file(new URL("./M194-mesh-compact-grid-isolated-candidate-v2.yaml",import.meta.url)).bytes();
for(const [width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape}});const driver=d;
  let unintended=0;
  const local=(e:readonly CoreEffect[])=>{unintended+=e.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)).length;return e};
  async function arrive(e:readonly CoreEffect[]):Promise<RenderFrame>{
   const read=local(e).find(e=>e.kind==="read_content");
   if(!read||read.kind!=="read_content")return frame(e);
   const bytes=read.path==="mesh.yaml"?candidate:await Bun.file(new URL("demos/3d-printer/"+read.path,root)).bytes();
   return frame(local(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes})));
  }
  function details(v:RenderFrame){return v.nodes.filter(n=>n.text||n.a11y.label).map(n=>({id:n.id,kind:n.kind,text:n.text,label:n.a11y.label,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));}
  driver.load(screen("origin"));
  const menu=await arrive(driver.send({kind:"navigate",target:"leveling.yaml",mode:"push"}));
  const mesh=await arrive(driver.send({kind:"navigate",target:"mesh.yaml",mode:"push"}));
  const footer=[];
  for(const label of ["Back","Home"]){
   const node=mesh.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);if(!node)throw Error("Missing footer "+label);
   const v=frame(local(driver.send({kind:"input",event:{kind:"focus",node_id:node.id,source:"button",timestamp:driver.now+1,repeat:false}})));
   footer.push({label,focus:v.focus_id,node:details(v).find(n=>n.id===node.id)});
  }
  records.push({width,height,shape,menu:details(menu),mesh:details(mesh),accept:mesh.nodes.find(n=>n.id==="leveling_confirmation")?.interaction.enabled,footer,unintended});
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual isolated demo runtime: original corner selector, candidate mesh ID-only fix; passive mesh before any checked corners. No effects external to Driver.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
