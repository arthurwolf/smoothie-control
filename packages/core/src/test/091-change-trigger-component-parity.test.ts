import {expect,it} from "bun:test";
import {DEFAULT_LIMITS,type JsonValue,type NodeDefinition} from "@smoothie-control/contracts";
import {validate_registry} from "../components/registry.ts";
import {validate_screen} from "../content/screen_decoder.ts";
import {ChangeTriggerState,settle_change_triggers} from "../state/change_triggers.ts";
import {config,required} from "./runtime_helpers.ts";
interface ComponentFixture {registry:Record<string,JsonValue>;screen:JsonValue;expected:JsonValue}
it("matches component trigger IDs, expression substitution and isolated state across TS/C++",async()=>{
 const executable=process.env.SC_NATIVE_TEST;if(!executable)throw new Error("Use the remote native qualification route");const root=new URL("../../../../",import.meta.url).pathname;
 const fixture=await Bun.file(`${root}contracts/fixtures/change-trigger-component-v0.1.json`).json() as ComponentFixture;
 const registry=required(validate_registry({components:fixture.registry}));const definition=required(validate_screen(fixture.screen,DEFAULT_LIMITS,"",{registry}));const triggers:JsonValue[]=[];
 const walk=(node:NodeDefinition):void=>{for(const trigger of node.on_change??[])triggers.push({owner:node.id,id:trigger.id,watch:trigger.watch,actions:trigger.then.map(action=>{if(action.kind!=="set_state")throw new Error("State-only trigger expected");return {key:action.key,condition:action.if??null,value_expr:action.value_expr??null};})});for(const child of node.children??[])walk(child);};walk(definition.root);
 let screen={...definition.state_defaults};const diagnostics:string[]=[];let actions=0;
 settle_change_triggers({state:new ChangeTriggerState(),definition,viewport:config().viewport,limits:DEFAULT_LIMITS,snapshot:()=>({screen,session:{},machine:null,capabilities:{}}),write(scope,key,value){if(scope!=="screen")throw new Error("Fixture must remain screen-scoped");screen={...screen,[key]:value};return {ok:true,value:undefined};},reserve_action:()=>++actions<=DEFAULT_LIMITS.max_actions_per_dispatch,diagnostic:error=>diagnostics.push(error.code)});
 expect(diagnostics).toEqual([]);const actual:JsonValue={triggers,screen};expect(fixture.expected).toEqual(actual);
 const child=Bun.spawn([executable,root,"--trigger-component-trace"],{stdout:"pipe",stderr:"pipe"});const [out,error,exit]=await Promise.all([new Response(child.stdout).text(),new Response(child.stderr).text(),child.exited]);expect(error).toBe("");expect(exit).toBe(0);expect(JSON.parse(out)).toEqual(actual);
});
