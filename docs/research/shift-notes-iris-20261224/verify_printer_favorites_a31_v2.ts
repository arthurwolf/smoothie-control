import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/printer/home.yaml","examples/interface-sets/printer/settings.yaml","examples/shared-screens/gestures-v1/settings.yaml","examples/shared-screens/gestures-v1/favorites.yaml","examples/shared-screens/gestures-v1/favorite-settings.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[480,480,"rect"],[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
for(const [width,height,shape] of sizes)for(const state of ["available","unavailable","unreported"]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;
  driver.send({kind:"machine_snapshot",snapshot:{session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}}});
  driver.send({kind:"host_root_changed",root:"settings",value:{available:true,display:{reduced_motion:false},gestures:{available:false,busy:false,status:"Special presses unavailable"},...(state==="unreported"?{}:{favorites:{available:state==="available",busy:false,status:"Empty",entries:[],kind:"open_screen",destinations:[]}})}});

  let v=frame(await deliver_authored(driver,request_controller_screen(driver,"printer","home.yaml")));
  const writes:unknown[]=[],external:unknown[]=[],keyboard:unknown[]=[];
  const update=(e:readonly CoreEffect[])=>{writes.push(...e.filter(x=>x.kind==="setting_write"));external.push(...e.filter(x=>x.kind==="machine_request"));keyboard.push(...e.filter(x=>String(x.kind).includes("keyboard")));if(e.some(x=>x.kind==="render"))v=frame(e);return e};
  const details=()=>v.nodes.map(n=>({id:n.id,kind:n.kind,label:n.a11y.label,text:n.text,value:n.value,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const activate=(id:string)=>{update(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));return update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}))};
  const open=async(label:string)=>{const n=v.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);if(!n?.interaction.enabled)throw Error("No "+label);const q=activate(n.id).find(e=>e.kind==="read_content");if(!q||q.kind!=="read_content")throw Error("No route "+label);update(await deliver_authored(driver,q));return q.path};
  const settings=await open("Interface settings and machine health"),gesture=await open("Special presses"),gestureInitial=details(),favorites=await open("Favorites"),initial=details();
  const empty=v.nodes.find(n=>n.id==="favorites_empty");if(!empty)throw Error("Missing empty state");
  const edit=v.nodes.find(n=>n.id==="favorites_edit");let builder:unknown,afterEdit:unknown,editFocus:unknown;
  if(edit?.interaction.enabled){
   update(driver.send({kind:"input",event:{kind:"focus",node_id:edit.id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));editFocus=details().find(n=>n.id===edit.id);
   const q=activate(edit.id).find(e=>e.kind==="read_content");if(!q||q.kind!=="read_content")throw Error("No direct editor");update(await deliver_authored(driver,q));builder=details();
   update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));afterEdit=details();
  }
  update(driver.send({kind:"input",event:{kind:"back",source:"button",repeat:false,timestamp:driver.now+1}}));const returned=details(),returnFocus=v.focus_id;
  records.push({width,height,shape,state,settings,gesture,gestureInitial,favorites,initial,builder,afterEdit,editFocus,returned,returnFocus,writes,external,keyboard});
 }catch(e){errors.push({width,height,shape,state,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual printer Home Settings Special presses Favorites empty state and available/unavailable/unreported host editor path, no writes.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
