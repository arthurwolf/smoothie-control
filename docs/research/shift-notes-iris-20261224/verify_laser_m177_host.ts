import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect,type MachineSnapshot,type RenderFrame,type InputEvent} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,load_controller_screen,deliver_authored} from "../../../packages/core/src/test/runtime_helpers.ts";
import {bind_pointer} from "../../../packages/browser-platform/src/input/pointer_adapter.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/shared-screens/machine-v1/common/motion.yaml","examples/shared-screens/machine-v1/motion/jog-axis.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts","packages/browser-platform/src/input/pointer_adapter.ts","packages/browser-platform/src/render/node_reconciler.ts"];
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
class MockElement {
 readonly dataset:Record<string,string>; constructor(id?:string){this.dataset=id?{nodeId:id}:{};}
 closest(selector:string){return selector==="[data-node-id]"&&this.dataset.nodeId?this:null;}
}
class MockInputElement extends MockElement {}
Object.defineProperty(globalThis,"Element",{configurable:true,value:MockElement});
Object.defineProperty(globalThis,"HTMLInputElement",{configurable:true,value:MockInputElement});
class MockSurface extends MockElement{
 readonly listeners=new Map<string,(e:unknown)=>void>();
 readonly ownerDocument={defaultView:{addEventListener(){},removeEventListener(){}},addEventListener(){},removeEventListener(){},hidden:false,elementFromPoint:()=>null};
 readonly captured=new Set<number>();
 addEventListener(k:string,fn:(e:unknown)=>void){this.listeners.set(k,fn);}
 removeEventListener(k:string){this.listeners.delete(k);}
 getBoundingClientRect(){return {left:0,top:0,width:800,height:480};}
 focus(){}
 contains(){return true;}
 setPointerCapture(id:number){this.captured.add(id);}
 hasPointerCapture(id:number){return this.captured.has(id);}
 releasePointerCapture(id:number){this.captured.delete(id);}
 emit(k:string,target:MockElement,x:number,y:number){this.listeners.get(k)?.({type:k,target,clientX:x,clientY:y,pointerType:"touch",pointerId:1,button:0,preventDefault(){},stopPropagation(){}});}
}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const axis={value:20,unit:"mm",observed_at:1000,validity:"known"} as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{jog:true},axes:{x:axis,y:axis,z:axis},outputs:{},temperatures:{},job:{state:"idle"},alarms:[]};
for(const modality of ["geometry_target","wheel_target","blank_target"] as const)for(const stale of ["fresh","stale_y","stale_all","no_status"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:800,height:480}});const driver=d;
  driver.send({kind:"machine_snapshot",snapshot});const path="shared/machine-v1/common/motion.yaml";
  let v=frame(await load_controller_screen(driver,"laser",path,path));
  const menu=v.nodes.find(n=>n.a11y.label==="Jog Y"),wheel=v.nodes.find(n=>n.a11y.label==="XY jog wheel");
  if(!menu||!wheel)throw Error("Initial menu or wheel absent");
  const at=(x:number,y:number)=>v.nodes.filter(n=>n.clip.width>0&&n.clip.height>0&&x>=n.clip.x&&x<n.clip.x+n.clip.width&&y>=n.clip.y&&y<n.clip.y+n.clip.height).map(n=>({id:n.id,kind:n.kind,label:n.a11y.label,clip:n.clip}));
  const hits=at(131,370);
  const id=modality==="geometry_target"?hits.at(-1)?.id:modality==="wheel_target"?wheel.id:undefined;
  const surface=new MockSurface();const target=id?new MockElement(id):surface;
  const events:InputEvent[]=[],machine:unknown[]=[],reads:string[]=[],diagnostics:unknown[]=[];let last:readonly CoreEffect[]=[];
  function update(effects:readonly CoreEffect[]){last=effects;machine.push(...effects.filter(e=>e.kind==="machine_request").map(e=>e.intent));reads.push(...effects.filter(e=>e.kind==="read_content").map(e=>e.path));diagnostics.push(...effects.filter(e=>e.kind==="diagnostic").map(e=>e.error));if(effects.some(e=>e.kind==="render"))v=frame(effects);return effects;}
  const unbind=bind_pointer({surface:surface as unknown as HTMLElement,frame:()=>v,now_ms:()=>driver.now+1,emit:event=>{events.push(event);update(driver.send({kind:"input",event}));return {ok:true,value:undefined};}});
  const menuState=()=>{const r=v.nodes.find(n=>n.id===menu.id);return r?{id:r.id,label:r.a11y.label,clip:r.clip,bounds:r.bounds,enabled:r.interaction.enabled}:null;};
  surface.emit("pointerdown",target,131,370);
  for(const y of [340,300,260,220,180,140,100,93])surface.emit("pointermove",target,131,y);
  surface.emit("pointerup",target,131,93);
  const scrolled=menuState(),gestureEvents=events.map(e=>e.kind),scrollTotal=events.filter(e=>e.kind==="scroll").reduce((a,e)=>a+e.dy,0);
  for(const timestamp of [2000,3000,4000])update(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp,axes:{...snapshot.axes,y:{...axis,value:timestamp/1000,observed_at:timestamp}}}},1000));
  const staleAxis={...axis,validity:"stale" as const};
  if(stale!=="fresh")update(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:stale==="no_status"?0:4001,axes:stale==="stale_y"?{...snapshot.axes,y:staleAxis}:stale==="stale_all"?{x:staleAxis,y:staleAxis,z:staleAxis}:snapshot.axes}},20000));
  else update(driver.send({kind:"tick"},20000));
  const afterExpired=menuState(),tapHits=at(134,152),tapTarget=tapHits.length?new MockElement(tapHits.at(-1)!.id):surface;
  surface.emit("pointerdown",tapTarget,134,152);surface.emit("pointerup",tapTarget,134,152);
  const read=last.find(e=>e.kind==="read_content");let returned=null;
  if(read?.kind==="read_content"){update(await deliver_authored(driver,read));update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));returned=menuState();}
  unbind();
  records.push({modality,stale,hits,wheel:{id:wheel.id,kind:wheel.kind,clip:wheel.clip},target:id,gestureEvents,scrollTotal,scrolled,afterExpired,tapHits,machine,reads,diagnostics,returned});
 }catch(e){errors.push({modality,stale,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Exact browser pointer adapter executed with minimal synthetic DOM event target shim, actual native WASM movement hub. Geometry-derived target is not a browser compositor hit test. Never deliver machine effects.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
