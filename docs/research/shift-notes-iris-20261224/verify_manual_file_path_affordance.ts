// M016/M056/M057: actual authored file path entry; machine intents intercepted, never delivered.
import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type MachineSnapshot,type CoreEffect,type RenderFrame} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/universal-large/jobs.yaml","examples/interface-sets/universal-small/jobs.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts"];
const sizes=[["universal-large",800,480,"rect"],["universal-large",600,400,"rect"],["universal-small",320,240,"rect"],["universal-small",256,144,"rect"],["universal-small",640,172,"rect"],["universal-small",360,360,"round"],["universal-small",240,240,"round"]] as const;
/** Record exact current fixture/runtime content identity. */
async function hashes(){const out:Record<string,string>={};for(const p of paths)out[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return out;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const selectedSizes=process.argv.includes("--pilot")?[sizes[0],sizes[3]]:sizes;
for(const [family,width,height,shape] of selectedSizes)for(const populated of [false,true])for(const inputMode of ["keyboard","touch_done"] as const){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d,snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{"job.list":true,"job.select":true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"idle"},job_listing:{complete:true,entries:populated?[{path:"/sd/another.nc",kind:"unknown",selectable:true}]:[]}};
  let unexpected=0;let v:RenderFrame;
  const update=(effects:readonly CoreEffect[])=>{if(effects.some(x=>x.kind==="render"))v=frame(effects);return effects;};
  const inert=(effects:readonly CoreEffect[])=>{unexpected+=effects.filter(x=>x.kind==="machine_request"||x.kind==="setting_write"||x.kind==="read_content").length;return update(effects);};
  driver.send({kind:"machine_snapshot",snapshot});
  v=frame(inert(await deliver_authored(driver,request_controller_screen(driver,family,"jobs.yaml"))));
  const focus=(id:string)=>inert(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const activate=()=>driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}});
  const tap=(id:string)=>{
   const n=v.nodes.find(n=>n.id===id);if(!n||n.clip.width<=0||n.clip.height<=0)throw Error("Touch target clipped: "+id);
   const point={x:n.clip.x+n.clip.width/2,y:n.clip.y+n.clip.height/2,id:1,source:"touch" as const,repeat:false};
   inert(driver.send({kind:"input",event:{kind:"pointer_down",...point,timestamp:driver.now+1}}));
   return driver.send({kind:"input",event:{kind:"pointer_up",...point,timestamp:driver.now+1}});
  };
  const type=(text:string)=>inert(driver.send({kind:"input",event:{kind:"text",text,edit_mode:"replace",source:"keyboard",repeat:false,timestamp:driver.now+1}}));
  const find=v.nodes.find(n=>n.id==="file_find"); if(!find)throw Error("Find not present");
  focus(find.id);inert(inputMode==="touch_done"?tap(find.id):activate());
  const field=v.nodes.find(n=>n.id==="job_path"); if(!field)throw Error("Path field absent");
  const button=()=>v.nodes.find(n=>n.text==="Select entered path"&&n.kind==="button");
  const initial=button(); if(!initial)throw Error("Selection button absent");
  const initialDisabled=!initial.interaction.enabled;
  const hint=()=>v.nodes.find(n=>n.text==="Exact path"||n.text==="Path · Enter/Done");
  const hintVisible=(n:ReturnType<typeof hint>)=>!!n&&n.clip.width>0&&n.clip.height>0&&n.clip.height===n.bounds.height&&n.clip.width===n.bounds.width;
  const initialHint=hint();
  focus(field.id);const focused=v.nodes.find(n=>n.id===field.id);
  const fieldFullyVisible=!!focused&&focused.clip.height>0&&focused.clip.width>0&&JSON.stringify(focused.bounds)===JSON.stringify(focused.clip);
  const fieldHint=hint();
  const hintSeen=hintVisible(initialHint)||hintVisible(fieldHint);
  // The browser preview touch entry's Done emits focus, text(replace), activate with source keyboard.
  // We replay that host boundary sequence; no actual physical or browser input.
  type("manual-file.nc");const typed=v.nodes.find(n=>n.id===field.id);const preCommitEnabled=button()?.interaction.enabled===true;
  const commit=inputMode==="touch_done"
    ?driver.send({kind:"input",event:{kind:"activate",source:"keyboard",repeat:false,timestamp:driver.now+1}})
    :driver.send({kind:"input",event:{kind:"key",key:"Enter",modifiers:[],pressed:true,source:"keyboard",repeat:false,timestamp:driver.now+1}});
  inert(commit);
  const committedValue=v.nodes.find(n=>n.id===field.id)?.value;
  const enabled=button()?.interaction.enabled===true;
  const selected=button();if(!selected)throw Error("Selection button disappeared");
  focus(selected.id);const focusedButton=button();const buttonFullyVisible=!!focusedButton&&focusedButton.clip.height>0&&focusedButton.clip.width>0&&JSON.stringify(focusedButton.bounds)===JSON.stringify(focusedButton.clip);
  const requested=update(inputMode==="touch_done"?tap(selected.id):activate());const machine=requested.filter(x=>x.kind==="machine_request");unexpected+=requested.filter(x=>x.kind==="read_content"||x.kind==="setting_write").length;
  const correctIntent=machine.length===1&&machine[0]!.intent.kind==="job_select"&&machine[0]!.intent.path==="/sd/manual-file.nc";
  const pendingDisabled=button()?.interaction.enabled!==true;
  let retryEnabled=false;
  if(machine.length===1){inert(driver.send({kind:"machine_completed",key:machine[0]!.key,delivery_state:"not_sent",result:{ok:false,error:{code:"timeout",message:"Synthetic selection timeout",retryable:false}}}));retryEnabled=button()?.interaction.enabled===true;}
  const finalEffects=driver.send({kind:"machine_snapshot",snapshot:{...snapshot,session_id:2,timestamp:1001}});inert(finalEffects);
  const staleDisabled=button()?.interaction.enabled!==true;
  records.push({family,size:[width,height],shape,populated,inputMode,hint:fieldHint?.text,initialHint:initialHint?.text,hintBounds:fieldHint?.bounds,hintClip:fieldHint?.clip,hintSeen,fieldDescription:field.a11y.description,initialDisabled,fieldLabel:field.a11y.label,fieldFullyVisible,typedValue:typed?.value,typedText:typed?.text,preCommitEnabled,committedValue,enabled,buttonFullyVisible,machine:machine.map(x=>x.intent),pendingDisabled,retryEnabled,staleDisabled,unexpected,passed:initialDisabled&&field.a11y.label==="Controller file path"&&fieldFullyVisible&&enabled&&buttonFullyVisible&&correctIntent&&pendingDisabled&&retryEnabled&&staleDisabled&&unexpected===0});
 }catch(e){errors.push({family,size:[width,height],shape,populated,inputMode,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(await hashes())===JSON.stringify(before),rr=records as {passed:boolean}[];
console.log(JSON.stringify({scope:"Actual authored Universal Jobs path entry in synthetic runtime, with keyboard Enter vs host-emitted touch Done commit, pointer tap for selection, and label/clip evidence. Intercept job_select and synthesize timeout; no controller delivery, no host actions; rectangular clip and runtime state, not pixels.",expectedCases:selectedSizes.length*4,actualCases:rr.length,passed:rr.filter(x=>x.passed).length,failed:rr.filter(x=>!x.passed).length,routeErrors:errors.length,stable,inputs:before,records,errors},null,2));if(!stable||errors.length||rr.length!==selectedSizes.length*4||rr.some(r=>!r.passed))process.exitCode=1;
