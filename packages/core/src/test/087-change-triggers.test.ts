import {describe,expect,test} from "bun:test";
import {DEFAULT_LIMITS,type JsonValue} from "@smoothie-control/contracts";
import {decode_screen_value as validate_screen} from "../index.ts";
import {Driver,frame,config,encode,required} from "./runtime_helpers.ts";
const assignment=(key:string,value:JsonValue)=>({kind:"set_state",scope:"screen",key,value});
const fixture=(triggers:JsonValue,defaults:Record<string,JsonValue>={}):Record<string,JsonValue>=>({schema_version:"0.1",id:"triggers",root:{id:"root",kind:"container",children:[{id:"value",kind:"value",bindings:{value:"screen.count"}}]},state_defaults:{count:0,...defaults},on_change:triggers});
/** Validate authored JSON, then feed the original author representation through the public loader. */
function load_fixture(driver:Driver,authored:JsonValue){
 const definition=required(validate_screen(authored,DEFAULT_LIMITS));const path=`${definition.id}.yaml`;
 const effects=driver.send({kind:"start",interface_id:"fixture-revision",entry_screen:path});const read=effects.find(effect=>effect.kind==="read_content");
 if(!read||read.kind!=="read_content")throw new Error("Expected content read");return driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes:encode(JSON.stringify(authored))});
}
describe("bounded authored change triggers",()=>{
 test("distinguishes a direct machine request from a screen entry request",()=>{
  const request={kind:"machine_request",intent:{kind:"refresh_status"}};
  const driver=new Driver();
  const effects=load_fixture(driver,{
   schema_version:"0.1",id:"activation",initial_focus:"refresh",on_enter:[request],
   root:{id:"root",kind:"container",children:[{
    id:"refresh",kind:"button",text:"Refresh",events:{activate:[request]},
   }]},
  });
  expect(effects.find(e=>e.kind==="machine_request")).toMatchObject({kind:"machine_request"});
  expect(effects.find(e=>e.kind==="machine_request")).not.toHaveProperty("direct_activation");
  const activation=driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
  expect(activation.find(e=>e.kind==="machine_request")).toMatchObject({direct_activation:true});
 });
 test("validates only dependency-driven state writes",()=>{
  expect(validate_screen(fixture([{id:"latch",watch:"machine.alarm",then:[assignment("count",1)]}]),DEFAULT_LIMITS).ok).toBe(true);
  for(const trigger of [{id:"x",watch:"time.ms",then:[]},{id:"x",watch:"true",then:[]},{id:"x",watch:"machine.alarm",then:[{kind:"back"}]},{id:"x",watch:"machine.alarm",then:[{...assignment("count",1),if:"pointer.pressed"}]}])expect(validate_screen(fixture([trigger]),DEFAULT_LIMITS).ok).toBe(false);
 });
 test("initial evaluation and nested writes settle before rendering",()=>{
  const d=new Driver();const effects=load_fixture(d,fixture([{id:"seed",watch:"screen.count",initial:true,then:[{...assignment("count",1),if:"screen.count == 0"}]},{id:"nested",watch:"screen.count",then:[assignment("latched",true)]}],{latched:false}));
  expect(frame(effects).nodes.find(n=>n.id==="value")?.value).toBe(1);
 });
 test("feedback is bounded and quarantined with a diagnostic",()=>{
  const d=new Driver();const effects=load_fixture(d,fixture([{id:"cycle",watch:"screen.count",initial:true,then:[assignment("count",{expr:"screen.count + 1"})]}]));
  expect(effects.some(e=>e.kind==="diagnostic"&&e.error.code==="trigger_budget_exceeded")).toBe(true);
  const count=frame(effects).nodes.find(n=>n.id==="value")?.value;
  expect(count).toBe(16);expect(d.send({kind:"tick"}).some(e=>e.kind==="diagnostic"&&e.error.code==="trigger_budget_exceeded")).toBe(false);
 });
});

test("state-only triggers preserve machine authorization even through navigation actions",()=>{
 for(const kind of ["navigate","machine_request","run_plugin","start_timer","show_dialog","play_sound"]){const candidate=fixture([{id:"unsafe",watch:"screen.count",then:[{kind,target:"other.yaml",mode:"push"}]}]);expect(validate_screen(candidate,DEFAULT_LIMITS).ok).toBe(false);}
});

test("equal outputs suppress writes; reconnect and stale metadata are explicit dependencies",()=>{
 const d=new Driver();load_fixture(d,fixture([{id:"connection",watch:"machine.connection_state",then:[assignment("count",{expr:"screen.count + 1"})]}]));
 const snapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1,capabilities:{},axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[]} as const;
 const first=d.send({kind:"machine_snapshot",snapshot});expect(frame(first).nodes.find(n=>n.id==="value")?.value).toBe(1);
 const equal=d.send({kind:"machine_snapshot",snapshot:{...snapshot,timestamp:2}});expect(frame(equal).nodes.find(n=>n.id==="value")?.value).toBe(1);
 const disconnected=d.send({kind:"machine_snapshot",snapshot:{...snapshot,connection_state:"disconnected"}});expect(frame(disconnected).nodes.find(n=>n.id==="value")?.value).toBe(2);
 const reconnected=d.send({kind:"machine_snapshot",snapshot});expect(frame(reconnected).nodes.find(n=>n.id==="value")?.value).toBe(3);
});

test("hidden trigger retirement and restoration initialize fresh baselines",()=>{
 const d=new Driver();const authored:JsonValue={schema_version:"0.1",id:"hide",root:{id:"root",kind:"container",children:[
  {id:"value",kind:"value",bindings:{value:"screen.count"}},
  {id:"go",kind:"button",text:"Toggle owner visibility",layout:{width:160,height:32},events:{activate:[assignment("shown",{expr:"!screen.shown"})]}},
  {id:"owner",kind:"text",text:"owned",visible_when:"screen.shown",on_change:[{id:"mount",watch:"screen.shown",initial:true,then:[assignment("count",{expr:"screen.count + 1"})]}]},
 ]},initial_focus:"go",state_defaults:{shown:true,count:0}};
 const initial=frame(load_fixture(d,authored));expect(initial.nodes.find(n=>n.id==="value")?.value).toBe(1);expect(initial.focus_id).toBe("go");
 const press=()=>d.send({kind:"input",event:{kind:"activate",source:"button",timestamp:d.now+1,repeat:false}});
 const hidden=frame(press());expect(hidden.nodes.some(n=>n.id==="owner")).toBe(false);expect(hidden.nodes.find(n=>n.id==="value")?.value).toBe(1);
 const restored=frame(press());expect(restored.nodes.some(n=>n.id==="owner")).toBe(true);expect(restored.nodes.find(n=>n.id==="value")?.value).toBe(2);
});

test("changing selected variants remounts node triggers despite reused IDs",()=>{
 const d=new Driver();const trigger=(value:number)=>[{id:"mount",watch:"screen.count",initial:true,then:[{...assignment("count",value),if:`screen.count != ${value}`}]}];
 const definition=fixture([],{});definition.root={id:"root",kind:"container",children:[{id:"value",kind:"value",bindings:{value:"screen.count"}},{id:"owner",kind:"text",on_change:trigger(1)}]};
 const value:Record<string,JsonValue>={...definition,variants:[{min_width:400,root:{id:"root",kind:"container",children:[{id:"value",kind:"value",bindings:{value:"screen.count"}},{id:"owner",kind:"text",on_change:trigger(2)}]}}]};
 expect(frame(load_fixture(d,value)).nodes.find(n=>n.id==="value")?.value).toBe(1);
 expect(frame(d.send({kind:"viewport_changed",viewport:{...config().viewport,width:500}})).nodes.find(n=>n.id==="value")?.value).toBe(2);
});

test("trigger declaration and action budgets validate before activation",()=>{
 const triggers=Array.from({length:33},(_,i)=>({id:`t${i}`,watch:"screen.count",then:[]}));expect(validate_screen(fixture(triggers),DEFAULT_LIMITS).ok).toBe(false);
 expect(validate_screen(fixture([{id:"x",watch:"screen.count",then:Array.from({length:17},()=>assignment("count",0))}]),DEFAULT_LIMITS).ok).toBe(false);
 expect(validate_screen(fixture([{id:"x",watch:"screen.count",then:[]},{id:"x",watch:"screen.count",then:[]}]),DEFAULT_LIMITS).ok).toBe(false);
 const distributed={...fixture(Array.from({length:16},(_,i)=>({id:`screen${i}`,watch:"screen.count",then:[]}))),root:{id:"root",kind:"container",on_change:Array.from({length:17},(_,i)=>({id:`node${i}`,watch:"screen.count",then:[]}))}};
 expect(validate_screen(distributed,DEFAULT_LIMITS).ok).toBe(false);
});

test("clock-driven visibility mounts triggers without making watch depend on time",()=>{
 const d=new Driver();const authored:JsonValue={schema_version:"0.1",id:"clock_visibility",root:{id:"root",kind:"container",children:[
  {id:"value",kind:"value",bindings:{value:"screen.count"}},
  {id:"owner",kind:"text",text:"timed",visible_when:"time.ms >= 10",on_change:[{id:"mount",watch:"screen.count",initial:true,then:[{...assignment("count",1),if:"screen.count == 0"}]}]},
 ]},state_defaults:{count:0}};
 expect(frame(load_fixture(d,authored)).nodes.find(n=>n.id==="value")?.value).toBe(0);
 expect(frame(d.send({kind:"tick"},10)).nodes.find(n=>n.id==="value")?.value).toBe(1);
});
