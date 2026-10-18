import {expect,test} from "bun:test";
import {DEFAULT_LIMITS,type JsonValue} from "@smoothie-control/contracts";
import {validate_screen} from "../content/screen_decoder.ts";
import {parse_binding} from "../state/binding_parser.ts";
import {evaluate_binding} from "../state/binding_evaluator.ts";
import {select_root} from "../layout/variants.ts";
import {Driver,frame,config,required} from "./runtime_helpers.ts";

const value_root=(expression:string)=>({id:"root",kind:"container",children:[{id:"value",kind:"value",bindings:{value:expression}}]});
test("conditional variants require true, obey viewport and preserve declaration ties",()=>{
 const definition=required(validate_screen({schema_version:"0.1",id:"conditional",root:value_root("0"),variants:[{when:"screen.enabled",min_width:400,priority:2,root:value_root("1")},{when:"screen.enabled",priority:1,root:value_root("2")},{when:"screen.enabled",priority:1,root:value_root("3")}]},DEFAULT_LIMITS));
 const snapshot={screen:{enabled:true},session:{},machine:null,capabilities:{}};
 expect(select_root(definition,config().viewport,snapshot,DEFAULT_LIMITS)).toBe(definition.variants![1]!.root);
 expect(select_root(definition,{...config().viewport,width:500},snapshot,DEFAULT_LIMITS)).toBe(definition.variants![0]!.root);
 for(const screen of [{enabled:false},{enabled:1},{}] as readonly Readonly<Record<string,JsonValue>>[])expect(select_root(definition,config().viewport,{...snapshot,screen},DEFAULT_LIMITS)).toBe(definition.root);
 expect(validate_screen({schema_version:"0.1",id:"invalid",root:value_root("0"),variants:[{when:"screen.(",root:value_root("1")}]},DEFAULT_LIMITS).ok).toBe(false);
});

test("mapping lookup preserves dotted keys and missing values remain unknown",()=>{
 const snapshot={screen:{key:"job.pause",map:{"job.pause":true,"job.resume":false}},session:{},machine:null,capabilities:{}};
 for(const [text,known,value] of [["at(screen.map, screen.key)",true,true],["at(screen.map, 'job.resume')",true,false],["at(screen.map, 'missing')",false,undefined]] as const){const result=evaluate_binding(required(parse_binding(text,DEFAULT_LIMITS)),snapshot,DEFAULT_LIMITS);expect(result.known).toBe(known);if(result.known&&value!==undefined)expect(result.value).toBe(value);}
});

test("machine snapshots switch roots without reload and invalidate reused binding IDs",()=>{
 const driver=new Driver();const definition=required(validate_screen({schema_version:"0.1",id:"machine-version",root:value_root("10"),variants:[{when:"at(machine.capabilities, 'laser')",root:value_root("20")} ]},DEFAULT_LIMITS));
 expect(frame(driver.load(definition)).nodes.find(n=>n.id==="value")?.value).toBe(10);
 const snapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1,capabilities:{laser:true},axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[]} as const;
 const instance=driver.runtime.get_snapshot().screen_instance_id;
 expect(frame(driver.send({kind:"machine_snapshot",snapshot})).nodes.find(n=>n.id==="value")?.value).toBe(20);
 expect(frame(driver.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:2,capabilities:{laser:false}}})).nodes.find(n=>n.id==="value")?.value).toBe(10);
 expect(driver.runtime.get_snapshot().screen_instance_id).toBe(instance);
});

test("root swaps retire remaining actions and queued reused trigger identities",()=>{
 const set=(key:string,value:JsonValue)=>({kind:"set_state",scope:"screen",key,value});
 const owner=(actions:JsonValue[])=>({id:"owner",kind:"text",on_change:[{id:"watch",watch:"screen.version",initial:true,then:actions}]});
 const root=(children:JsonValue[])=>({id:"root",kind:"container",children:[{id:"value",kind:"value",bindings:{value:"screen.stale"}},...children]});
 const definition=required(validate_screen({schema_version:"0.1",id:"retirement",state_defaults:{version:0,stale:0},root:root([owner([set("version",1),set("stale",99)]),{id:"queued",kind:"text",on_change:[{id:"watch",watch:"screen.version",initial:true,then:[set("stale",98)]}]}]),variants:[{when:"screen.version == 1",root:root([owner([]),{id:"queued",kind:"text",on_change:[{id:"watch",watch:"screen.version",initial:true,then:[set("stale",7)]}]}])}]},DEFAULT_LIMITS));
 expect(frame(new Driver().load(definition)).nodes.find(n=>n.id==="value")?.value).toBe(7);
});
