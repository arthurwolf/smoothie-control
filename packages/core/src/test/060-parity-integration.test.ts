// External
import { expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type CoreEffect, type JsonValue } from "@smoothie-control/contracts";
import { Driver, encode, screen } from "./runtime_helpers.ts";

/** Project stable shared observations without comparing optional representation details. */
function project(effect:CoreEffect):JsonValue {
 switch(effect.kind){
  case "read_content":return {kind:effect.kind,path:effect.path,revision:effect.package_revision,key:[effect.key.session_id,effect.key.request_id]};
  case "render":return {kind:effect.kind,revision:effect.frame.revision,nodes:effect.frame.nodes.map(node=>({id:node.id,bounds:{...node.bounds},clip:{...node.clip},text:node.text??null,value:node.value??null,enabled:node.interaction.enabled,focused:node.interaction.focused,unknown:node.interaction.unknown}))};
  case "cancel":return {kind:effect.kind,key:[effect.key.session_id,effect.key.request_id]};
  case "request_completed":return {kind:effect.kind,key:[effect.key.session_id,effect.key.request_id],ok:effect.result.ok,code:effect.result.ok?null:effect.result.error.code};
  case "diagnostic":return {kind:effect.kind,code:effect.error.code};
  default:throw new Error(`Unexpected trace effect ${effect.kind}`);
 }
}
it("should produce identical observable navigation and rendering traces in both compiled cores",async()=>{
 const executable=process.env.SC_NATIVE_TEST;
 if(!executable)throw new Error("Run this parity test through native/core/qualification/run.sh so the native core is compiled first");
 const root=new URL("../../../../",import.meta.url).pathname;
 const child=Bun.spawn([executable,root,"--trace"],{stdout:"pipe",stderr:"pipe"});
 const [native_text,native_error,exit_code]=await Promise.all([new Response(child.stdout).text(),new Response(child.stderr).text(),child.exited]);
 expect(native_error).toBe("");expect(exit_code).toBe(0);const native_trace:unknown=JSON.parse(native_text);
 const driver=new Driver({limits:{...DEFAULT_LIMITS,request_timeout_ms:5}});const trace:JsonValue[]=[];
 const capture=(effects:readonly CoreEffect[]):readonly CoreEffect[]=>{const s=driver.runtime.get_snapshot();trace.push({session:s.session_id,revision:s.revision,screen:s.screen_id??null,instance:s.screen_instance_id??null,stack:s.stack_depth,pending:s.pending_count,shutdown:s.shutdown,effects:effects.map(project)});return effects;};
 const reads=capture(driver.send({kind:"start",package_revision:"trace-revision",entry_screen:"a.yaml"}));const first=reads.find(effect=>effect.kind==="read_content");if(first?.kind!=="read_content")throw new Error("No first read");
 const a=screen("a",[{id:"value",kind:"value",bindings:{value:"screen.count"}},{id:"button",kind:"button",text:"Set",events:{activate:[{kind:"set_state",scope:"screen",key:"count",value:3}]}}],{initial_focus:"button",state_defaults:{count:1}});
 capture(driver.send({kind:"content_loaded",key:first.key,path:first.path,bytes:encode(JSON.stringify(a))}));capture(driver.send({kind:"input",event:{kind:"activate",source:"platform",timestamp:driver.now+1,repeat:false}}));const next=capture(driver.send({kind:"navigate",target:"b.yaml",mode:"push"}));const second=next.find(effect=>effect.kind==="read_content");if(second?.kind!=="read_content")throw new Error("No second read");capture(driver.send({kind:"content_loaded",key:second.key,path:second.path,bytes:encode(JSON.stringify(screen("b")))}));capture(driver.send({kind:"input",event:{kind:"back",source:"platform",timestamp:driver.now+1,repeat:false}}));const third=capture(driver.send({kind:"navigate",target:"r.yaml",mode:"push"})).find(effect=>effect.kind==="read_content");if(third?.kind!=="read_content")throw new Error("No third read");
 capture(driver.send({kind:"content_loaded",key:third.key,path:third.path,bytes:encode("{\"schema_version\":\"0.1\",\"id\":\"r\",\"initial_focus\":\"a\",\"root\":{\"id\":\"root\",\"kind\":\"container\",\"layout\":{\"direction\":\"column\"},\"children\":[{\"id\":\"sc\",\"kind\":\"container\",\"layout\":{\"overflow\":\"scroll\",\"height\":60,\"direction\":\"column\"},\"children\":[{\"id\":\"a\",\"kind\":\"button\",\"text\":\"a\",\"layout\":{\"height\":30}},{\"id\":\"b\",\"kind\":\"button\",\"text\":\"b\",\"layout\":{\"height\":30}},{\"id\":\"c\",\"kind\":\"button\",\"text\":\"c\",\"layout\":{\"height\":30}},{\"id\":\"d\",\"kind\":\"button\",\"text\":\"d\",\"layout\":{\"height\":30}},{\"id\":\"e\",\"kind\":\"button\",\"text\":\"e\",\"layout\":{\"height\":30}}]}]}}")}));
 for(const kind of ["focus_next","focus_next","focus_next","focus_previous"] as const)capture(driver.send({kind:"input",event:{kind,source:"platform",timestamp:driver.now+1,repeat:false}}));
 capture(driver.send({kind:"input",event:{kind:"scroll",node_id:"sc",dx:0,dy:60,source:"pointer",timestamp:driver.now+1,repeat:false}}));
 capture(driver.send({kind:"input",event:{kind:"focus_next",source:"platform",timestamp:driver.now+1,repeat:false}}));
 capture(driver.send({kind:"input",event:{kind:"back",source:"platform",timestamp:driver.now+1,repeat:false}}));
 capture(driver.send({kind:"viewport_changed",viewport:{width:100,height:240,scale:1,shape:"rect",density:1,orientation:"landscape",safe_insets:{top:0,right:0,bottom:0,left:0}}}));capture(driver.send({kind:"navigate",target:"timeout.yaml",mode:"replace",key:{session_id:99,request_id:1}}));capture(driver.send({kind:"tick"},5));capture(driver.send({kind:"shutdown"}));capture(driver.send({kind:"shutdown"}));
 expect(native_trace).toEqual(trace);
});
