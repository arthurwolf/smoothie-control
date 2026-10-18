import {expect,it} from "bun:test";
import {readFileSync} from "node:fs";
import {DEFAULT_LIMITS,type JsonValue,type ScError,type ScreenDefinition} from "@smoothie-control/contracts";
import {validate_screen} from "../content/screen_decoder.ts";
import {ChangeTriggerState,settle_change_triggers} from "../state/change_triggers.ts";
import type {BindingSnapshot} from "../state/binding_evaluator.ts";
import {config,required} from "./runtime_helpers.ts";
interface TraceStep {label:string;screen_patch?:Record<string,JsonValue>;session_patch?:Record<string,JsonValue>;machine?:JsonValue}
interface TraceRow {label:string;screen:Record<string,JsonValue>;diagnostics:string[]}
interface TraceCase {name:string;screen:JsonValue;steps:TraceStep[];expected:TraceRow[]}
it("qualifies authored trigger traces against explicit expectations and the compiled C++ engine",async()=>{
 const executable=process.env.SC_NATIVE_TEST;if(!executable)throw new Error("Use the remote native/core/qualification/run.sh route");
 const root=new URL("../../../../",import.meta.url).pathname;
 const fixture=JSON.parse(readFileSync(`${root}/contracts/fixtures/change-triggers-v0.1.json`,"utf8")) as {cases:TraceCase[]};
 const traces=fixture.cases.map(test=>{
  const definition:ScreenDefinition=required(validate_screen(test.screen,DEFAULT_LIMITS));const state=new ChangeTriggerState();let screen={...definition.state_defaults},session={...definition.session_defaults};let machine:JsonValue=null;const rows:TraceRow[]=[];
  const capture=(label:string)=>{const errors:ScError[]=[];let actions=0;const snapshot=():BindingSnapshot=>({screen,session,machine,capabilities:{}});
   settle_change_triggers({state,definition,viewport:config().viewport,limits:DEFAULT_LIMITS,snapshot,write(scope,key,value){if(scope==="screen")screen={...screen,[key]:value};else session={...session,[key]:value};return {ok:true,value:undefined};},reserve_action:()=>++actions<=DEFAULT_LIMITS.max_actions_per_dispatch,diagnostic:e=>errors.push(e)});
   rows.push({label,screen:{...screen},diagnostics:errors.map(e=>e.code)});
  };
  capture("initialize");for(const step of test.steps){screen={...screen,...step.screen_patch};session={...session,...step.session_patch};if(Object.hasOwn(step,"machine"))machine=step.machine!;capture(step.label);}
  expect(rows).toEqual(test.expected);return {name:test.name,steps:rows};
 });
 const child=Bun.spawn([executable,root,"--trigger-trace"],{stdout:"pipe",stderr:"pipe"});const [output,error,exit]=await Promise.all([new Response(child.stdout).text(),new Response(child.stderr).text(),child.exited]);expect(error).toBe("");expect(exit).toBe(0);expect(JSON.parse(output)).toEqual(traces);
});
