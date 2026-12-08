// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type CoreEffect } from "@smoothie-control/contracts";
import { Driver, encode, frame, screen, theme } from "./runtime_helpers.ts";

/** Locate an externally observable content request from public effects. */
function read_effect(effects:readonly CoreEffect[]) {const read=effects.find(effect=>effect.kind==="read_content");if(!read||read.kind!=="read_content")throw new Error("Missing content request");return read;}
const counter = () => screen("counter",[
 {id:"readout",kind:"value",bindings:{value:"screen.count"}},
 {id:"increment",kind:"button",text:"Increment",events:{activate:[{kind:"set_state",scope:"screen",key:"count",value:3}]}}
],{state_defaults:{count:1},initial_focus:"increment"});
describe("public runtime transactions",()=>{
 for(const zeroFirst of [true,false]){
  it(`tracks setpoint and zero-output delivery independently with ${zeroFirst?"zero":"setpoint"} completing first`,()=>{
   const driver=new Driver();
   try {
    driver.load(screen("output-editor",[
     {id:"setpoint-status",kind:"text",bindings:{text:"screen.output_setpoint_delivery"}},
     {id:"zero-status",kind:"text",bindings:{text:"screen.output_zero_delivery"}},
     {id:"apply",kind:"button",text:"Apply",events:{activate:[{kind:"machine_request",intent:{kind:"set_output",output_id:"heater",unit:"celsius",value:185}}]}},
     {id:"off",kind:"button",text:"Off",events:{activate:[{kind:"machine_request",intent:{kind:"set_output",output_id:"heater",unit:"celsius",value:0}}]}},
    ],{state_defaults:{output_setpoint_delivery:"",output_zero_delivery:""},initial_focus:"apply"}));
    const activate=()=>driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
    const request=(effects:readonly CoreEffect[])=>{
     const effect=effects.find(candidate=>candidate.kind==="machine_request");
     if(effect?.kind!=="machine_request")throw new Error("Missing output request");
     return effect;
    };
    const status=(effects:readonly CoreEffect[],id:string)=>frame(effects).nodes.find(node=>node.id===id)?.text;
    const submitted=activate();
    const apply=request(submitted);
    expect(status(submitted,"setpoint-status")).toBe("pending");
    expect(activate().some(effect=>effect.kind==="machine_request")).toBe(false);
    driver.send({kind:"input",event:{kind:"focus",node_id:"off",source:"button",timestamp:driver.now+1,repeat:false}});
    const switchedOff=activate();
    const off=request(switchedOff);
    expect(status(switchedOff,"zero-status")).toBe("pending");
    expect(activate().some(effect=>effect.kind==="machine_request")).toBe(false);
    const settleApply=()=>driver.send({kind:"machine_completed",key:apply.key,delivery_state:"not_sent",
     result:{ok:false,error:{code:"permission_denied",message:"Fixture denied request",retryable:false}}});
    const settleOff=()=>driver.send({kind:"machine_completed",key:off.key,delivery_state:"acknowledged",result:{ok:true,value:null}});
    const first=zeroFirst?settleOff():settleApply();
    expect(status(first,zeroFirst?"setpoint-status":"zero-status")).toBe("pending");
    const last=zeroFirst?settleApply():settleOff();
    expect(status(last,"setpoint-status")).toBe("not_sent");
    expect(status(last,"zero-status")).toBe("acknowledged");
    expect(driver.runtime.get_snapshot().pending_count).toBe(0);
   } finally { driver.runtime.dispose(); }
  });
 }
 it("shares pending override delivery across navigation and keeps channels independent",()=>{
  const driver=new Driver();
  const defaults={override_feed_delivery:"",override_flow_delivery:""};
  const editor=(target:"feed"|"flow",percent:number)=>screen(target,[
   ...(["feed","flow"] as const).map(channel=>({id:channel,kind:"text" as const,bindings:{text:`session.override_${channel}_delivery`}})),
   {id:"apply",kind:"button",text:"Apply",events:{activate:[{kind:"machine_request",intent:{kind:"set_override",target,percent}}]}},
  ],{session_defaults:defaults,initial_focus:"apply"});
  const press=(kind:"activate"|"back")=>driver.send({kind:"input",event:{kind,source:"button",timestamp:driver.now+1,repeat:false}});
  const request=(effects:readonly CoreEffect[])=>{
   const effect=effects.find(candidate=>candidate.kind==="machine_request");
   if(effect?.kind!=="machine_request")throw new Error("Missing override request");
   return effect;
  };
  const status=(effects:readonly CoreEffect[],id:string)=>frame(effects).nodes.find(node=>node.id===id)?.text;
  const open=(target:"feed"|"flow")=>{
   const read=read_effect(driver.send({kind:"navigate",target:`${target}.yaml`,mode:"push"}));
   const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes:encode(JSON.stringify(editor(target,95)))});
   expect(effects.some(effect=>effect.kind==="cancel")).toBe(false);
   return effects;
  };
  try {
   driver.load(editor("feed",50));
   const submitted=request(press("activate"));
   expect(status(open("feed"),"feed")).toBe("pending");
   expect(press("activate").some(effect=>effect.kind==="machine_request")).toBe(false);
   open("flow");
   const flow=request(press("activate"));
   const settled=driver.send({kind:"machine_completed",key:submitted.key,delivery_state:"not_sent",
    result:{ok:false,error:{code:"permission_denied",message:"Fixture denied request",retryable:false}}});
   expect(status(settled,"feed")).toBe("not_sent");
   expect(status(settled,"flow")).toBe("pending");
   expect(status(press("back"),"flow")).toBe("pending");
   const retry=request(press("activate"));
   expect(retry.intent).toEqual({kind:"set_override",target:"feed",percent:95});
   const flowSettled=driver.send({kind:"machine_completed",key:flow.key,delivery_state:"acknowledged",result:{ok:true,value:null}});
   expect(status(flowSettled,"flow")).toBe("acknowledged");
   expect(status(flowSettled,"feed")).toBe("pending");
   const feedSettled=driver.send({kind:"machine_completed",key:retry.key,delivery_state:"outcome_unknown",
    result:{ok:false,error:{code:"timeout",message:"Fixture lost acknowledgement",retryable:true}}});
   expect(status(feedSettled,"feed")).toBe("uncertain");
   expect(driver.runtime.get_snapshot().pending_count).toBe(0);
  } finally { driver.runtime.dispose(); }
 });
 for (const kind of ["job_start", "job_cancel"] as const) {
  it(`should keep one ${kind} request pending until the service responds`,()=> {
   const driver=new Driver();
   driver.load(screen("job-action",[
    {id:"delivery",kind:"text",bindings:{text:`screen.${kind}_delivery ?? "ready"`}},
    {id:"submit",kind:"button",text:"Submit",events:{activate:[{kind:"machine_request",intent:{kind}}]}},
   ],{initial_focus:"submit"}));
   const activate=()=>driver.send({kind:"input",event:{
    kind:"activate",source:"button",timestamp:driver.now+1,repeat:false,
   }});
   const submitted=activate();
   const request=submitted.find(effect=>effect.kind==="machine_request");
   if(request?.kind!=="machine_request") throw new Error("Missing first machine request");
   expect(frame(submitted).nodes.find(node=>node.id==="delivery")?.text).toBe("pending");
   expect(activate().some(effect=>effect.kind==="machine_request")).toBe(false);
   expect(driver.runtime.get_snapshot().pending_count).toBe(1);
   const refused=driver.send({kind:"machine_completed",key:request.key,delivery_state:"not_sent",
    result:{ok:false,error:{code:"permission_denied",message:"Fixture denied request",retryable:false}}});
   expect(frame(refused).nodes.find(node=>node.id==="delivery")?.text).toBe("not_sent");
   expect(driver.runtime.get_snapshot().pending_count).toBe(0);
   const retry=activate().find(effect=>effect.kind==="machine_request");
   expect(retry?.kind).toBe("machine_request");
   if(retry?.kind!=="machine_request") throw new Error("Missing retried machine request");
   expect(retry.key).not.toEqual(request.key);
   const uncertain=driver.send({kind:"machine_completed",key:retry.key,delivery_state:"outcome_unknown",
    result:{ok:false,error:{code:"timeout",message:"Fixture lost acknowledgement",retryable:false}}});
   expect(frame(uncertain).nodes.find(node=>node.id==="delivery")?.text).toBe("uncertain");
   driver.runtime.dispose();
  });
 }
 it("should retain screen instance and local state when returning from a pushed screen",()=>{
  const driver=new Driver();const initial=frame(driver.load(counter()));const instance=initial.screen_instance_id;
  const changed=frame(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));
  expect(changed.nodes.find(node=>node.id==="readout")?.value).toBe(3);
  driver.load(screen("other"));const restored=frame(driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}}));
  expect(restored.screen_instance_id).toBe(instance);expect(restored.nodes.find(node=>node.id==="readout")?.value).toBe(3);expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
 });
 it("should keep the committed screen and complete the host key when a candidate cannot decode",()=>{
  const driver=new Driver();driver.load(counter());const before=driver.runtime.get_snapshot();const key={session_id:99,request_id:8};
  const read=read_effect(driver.send({kind:"navigate",target:"bad.yaml",mode:"replace",key}));
  const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes:encode("schema_version: wrong")});
  const after=driver.runtime.get_snapshot();expect(after.screen_instance_id).toBe(before.screen_instance_id);expect(after.revision).toBe(before.revision);expect(after.pending_count).toBe(0);
  expect(effects.some(effect=>effect.kind==="request_completed"&&effect.key.request_id===8&&!effect.result.ok)).toBe(true);
 });
 it("should cancel a timed-out candidate without changing the visible owner",()=>{
  const driver=new Driver({limits:{...DEFAULT_LIMITS,request_timeout_ms:5}});driver.load(counter());const before=driver.runtime.get_snapshot();
  const read=read_effect(driver.send({kind:"navigate",target:"later.yaml",mode:"replace",key:{session_id:77,request_id:1}}));
  const effects=driver.send({kind:"tick"},5);expect(effects.some(effect=>effect.kind==="cancel"&&effect.key.request_id===read.key.request_id)).toBe(true);
  expect(effects.some(effect=>effect.kind==="request_completed"&&!effect.result.ok&&effect.result.error.code==="timeout")).toBe(true);expect(driver.runtime.get_snapshot().screen_instance_id).toBe(before.screen_instance_id);
 });
 it("should roll back state and lifecycle effects when candidate enter attempts recursive navigation",()=>{
  const driver=new Driver();driver.load(counter());const before=driver.runtime.get_snapshot();const read=read_effect(driver.send({kind:"navigate",target:"recursive.yaml",mode:"replace"}));
  const recursive=screen("recursive",[],{on_enter:[{kind:"set_state",scope:"session",key:"leak",value:9},{kind:"navigate",target:"unexpected.yaml",mode:"push"}]});
  const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes:encode(JSON.stringify(recursive))});
  expect(driver.runtime.get_snapshot().screen_instance_id).toBe(before.screen_instance_id);expect(effects.some(effect=>effect.kind==="read_content")).toBe(false);expect(effects.some(effect=>effect.kind==="diagnostic")).toBe(true);
 });
 it("should reject a decreasing host clock without committing any local state",()=>{
  const driver=new Driver();driver.load(counter());const before=driver.runtime.get_snapshot();const result=driver.runtime.dispatch({kind:"tick",now_ms:0});expect(result.ok).toBe(false);expect(driver.runtime.get_snapshot()).toEqual(before);
 });
 // The engine commits a replacement whose text cannot be measured and reports the failure as a diagnostic,
 // like the firmware, rather than keeping the previous screen.
 it("should commit the replacement with a measurement diagnostic when measurement fails",()=>{
  let reject=false;const driver=new Driver({measurement_port:{measure_text:()=>{if(reject)throw new Error("Fixture adapter failure");return {ok:true,value:{width:8,height:16,baseline:12}};},measure_asset:()=>({ok:true,value:{width:32,height:32}})}});
  driver.load(counter());const before=driver.runtime.get_snapshot();const read=read_effect(driver.send({kind:"navigate",target:"replacement.yaml",mode:"replace"}));reject=true;
  const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes:encode(JSON.stringify(screen("replacement",[{id:"label",kind:"text",text:"Label"}])))});
  expect(effects.some(effect=>effect.kind==="diagnostic"&&effect.error.code==="measurement_failed")).toBe(true);
  const after=driver.runtime.get_snapshot();expect(after.screen_id).toBe("replacement");expect(after.screen_instance_id).not.toBe(before.screen_instance_id);expect(after.pending_count).toBe(0);
 });
 it("should retain the lower valid theme and navigation state when a theme update is rejected",()=>{
  const driver=new Driver();driver.load(counter());const before=driver.runtime.get_snapshot();const result=driver.runtime.dispatch({kind:"theme_changed",tokens:{...theme,colors:{}},now_ms:driver.now+1});expect(result.ok).toBe(true);if(result.ok){expect(result.value.some(effect=>effect.kind==="diagnostic"&&effect.error.code==="invalid_theme")).toBe(true);expect(result.value.some(effect=>effect.kind==="render")).toBe(false);}
  // The engine reports the rejected theme only as a diagnostic effect; runtime state, including last_error, is unchanged.
  expect(driver.runtime.get_snapshot()).toEqual(before);
 });
 it("should open a long reading dialog with current text and restore focus on close",()=>{
  const driver=new Driver();
  driver.load(screen("reading",[{id:"read",kind:"button",text:"Read alarms",events:{activate:[{
   kind:"show_dialog",text_expr:"screen.observations",dialog:{
    id:"read-alarms",text:"Alarm observations unavailable",choices:[{id:"done",label:"Done"}],cancelable:true,
   },
  }]}}],{initial_focus:"read",state_defaults:{observations:"First observation\n\nLast observation"}}));
  const opened=driver.send({kind:"input",event:{
   kind:"activate",source:"encoder",timestamp:driver.now+1,repeat:false,
  }});
  const modal=opened.find(effect=>effect.kind==="platform_dialog");
  expect(modal?.dialog.text).toBe("First observation\n\nLast observation");
  if(!modal)throw Error("Expected an open reading dialog");
  const closed=driver.send({kind:"dialog_result",key:modal.key,dialog_id:modal.dialog.id,result:"done"});
  expect(frame(closed).focus_id).toBe("read");
 });
 it("should terminate an owned modal when replacement disposes its screen",()=>{
  const driver=new Driver();driver.load(screen("modal",[{id:"open",kind:"button",text:"Open",events:{activate:[{kind:"show_dialog",dialog:{id:"question",text:"Fixture",cancelable:true,choices:[{id:"ok",label:"Accept"}]}}]}}],{initial_focus:"open"}));
  const opened=driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});const dialog=opened.find(effect=>effect.kind==="platform_dialog");expect(dialog?.kind).toBe("platform_dialog");
  const read=read_effect(driver.send({kind:"navigate",target:"replacement.yaml",mode:"replace"}));const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes:encode(JSON.stringify(screen("replacement")))});
  expect(effects.some(effect=>effect.kind==="request_completed"&&!effect.result.ok&&effect.result.error.code==="canceled")).toBe(true);expect(driver.runtime.get_snapshot().pending_count).toBe(0);
 });
 it("should remove plugin-scoped views and prohibit authored machine actions",()=>{
  const driver=new Driver();driver.load(counter());const owner=driver.runtime.get_snapshot().screen_instance_id;
  const guest=screen("guest",[{id:"danger",kind:"button",text:"Request",events:{activate:[{kind:"machine_request",intent:{kind:"stop"}}]}}],{initial_focus:"danger"});
  driver.send({kind:"plugin_scene",session_id:5,screen:guest,scene_revision:1});
  const result=driver.runtime.dispatch({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false},now_ms:driver.now+1});expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe("permission_denied");
  driver.send({kind:"plugin_scope_retired",plugin_session_id:5,reason:"Fixture ended"});expect(driver.runtime.get_snapshot().screen_instance_id).toBe(owner);
 });
 it("should cancel local work once on shutdown and reject dispatch after disposal",()=>{
  const driver=new Driver();driver.load(counter());driver.send({kind:"navigate",target:"pending.yaml",mode:"push"});const effects=driver.send({kind:"shutdown"});expect(effects.some(effect=>effect.kind==="cancel")).toBe(true);expect(driver.send({kind:"shutdown"})).toEqual([]);driver.runtime.dispose();expect(driver.runtime.dispatch({kind:"tick",now_ms:driver.now+1}).ok).toBe(false);
 });
});
