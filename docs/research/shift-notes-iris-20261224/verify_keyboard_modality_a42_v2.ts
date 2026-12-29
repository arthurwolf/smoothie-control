import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type InputEvent} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame} from "../../../packages/core/src/test/runtime_helpers.ts";
import {bind_modality,note_modality} from "../../../packages/browser-platform/src/input/modality_adapter.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal-small/home.yaml","packages/browser-platform/src/input/modality_adapter.ts","web/src/styles/shell.css","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const r:Record<string,string>={};for(const p of paths)r[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return r}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
(globalThis as any).Node=EventTarget;
function key(key:string){const e=new Event("keydown");Object.assign(e,{key,ctrlKey:false,metaKey:false,altKey:false});return e}
for(const [width,height,shape] of [[256,144,"rect"],[320,240,"rect"],[640,172,"rect"],[360,360,"round"],[480,480,"rect"]] as const) {
 let d:Driver|undefined;let clean:(()=>void)|undefined;
 try{
 d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape}});
 const driver=d;driver.send({kind:"machine_snapshot",snapshot:{session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},interface_profile:{status:"ready",source:"fixture",printer:true,cnc:false,laser:false,plotter:false,lathe:false}}});const read=driver.send({kind:"start",interface_id:"universal-small",entry_screen:"home.yaml"}).find(e=>e.kind==="read_content");if(!read||read.kind!=="read_content")throw Error("missing Home");
 let v=frame(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes:await Bun.file(new URL(paths[0],root)).bytes()}));
 const doc=new EventTarget();const surface=Object.assign(new EventTarget(),{ownerDocument:doc,dataset:{},contains:()=>false}) as unknown as HTMLElement;
 let external=0;const emitted:InputEvent[]=[];
 const send=(event:InputEvent)=>{note_modality(surface,event);emitted.push(event);const effects=driver.send({kind:"input",event});external+=effects.filter(x=>["machine_request","setting_write","plugin_request"].includes(x.kind)).length;if(effects.some(x=>x.kind==="render"))v=frame(effects);return {ok:true as const,value:undefined}};
 clean=bind_modality({surface,has_focus:()=>!!v.focus_id,now_ms:()=>driver.now+1,emit:send});
 function state(){const n=v.nodes.find(x=>x.id===v.focus_id);return {modality:surface.dataset.modality,focus:v.focus_id??null,focused:n?.interaction.focused??false,bounds:n?.bounds,clip:n?.clip}}
 const initial=state();doc.dispatchEvent(key("Tab"));surface.dispatchEvent(new Event("focusin"));const entered=state();if(entered.modality!=="keys"||!entered.focus||!entered.focused)throw Error("keyboard entry "+JSON.stringify(entered));
 const next=()=>send({kind:"focus_move",direction:"right",source:"keyboard",timestamp:driver.now+1,repeat:false});
 doc.dispatchEvent(key("ArrowRight"));next();const moved=state();if(moved.modality!=="keys"||!moved.focus||!moved.focused||moved.focus===entered.focus)throw Error("first move "+JSON.stringify(moved));
 doc.dispatchEvent(new Event("pointerdown"));const pointer=state();if(pointer.modality!=="pointer")throw Error("pointer modality");
 doc.dispatchEvent(key("ArrowDown"));send({kind:"focus_move",direction:"down",source:"keyboard",timestamp:driver.now+1,repeat:false});const returned=state();if(returned.modality!=="keys"||!returned.focus||!returned.focused)throw Error("keyboard return");
 if(external)throw Error("external effects");
 records.push({width,height,shape,initial,entered,moved,pointer,returned,emitted,external});
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{clean?.();d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual browser modality adapter against deterministic EventTarget surface with exact current native Home and focus dispatch; no actual DOM layout/CSS rendering",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2))
