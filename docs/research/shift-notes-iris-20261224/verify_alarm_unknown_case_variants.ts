// M024/N/A3 diagnostic. Synthetic event replay through existing native WASM only.
// No machine commands, no build, no writes to authored screen files.
import { createHash } from "node:crypto";
import { COMPONENT_REGISTRY, type MachineSnapshot } from "../../../packages/contracts/src/index.ts";
import { config, Driver, frame, load_controller_screen } from "../../../packages/core/src/test/runtime_helpers";
const root=new URL("../../../",import.meta.url);
const inputs=[
 "examples/interface-sets/universal-large/alarms.yaml",
 "examples/interface-sets/universal-large/health-center.yaml",
 "examples/interface-sets/universal-small/alarms.yaml",
 "examples/interface-sets/universal-small/health-center.yaml",
 "examples/shared-screens/machine-v1/diagnostics/alarms.yaml",
 "examples/shared-screens/machine-v1/diagnostics/health.yaml",
 "packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm",
 "packages/core/generated/screen_compiler.mjs","packages/core/src/test/runtime_helpers.ts",
 "packages/core/src/test/206-operator-alarms-integration.test.ts",
 "native/core/src/content_encode.cpp"
];
async function hashes() {
 const out:Record<string,string>={};
 for(const path of inputs)out[path]=createHash("sha256").update(await Bun.file(new URL(path,root)).bytes()).digest("hex");
 return out;
}
const before=await hashes();
const viewports=[
 {family:"universal-large",width:800,height:480,shape:"rect"},
 {family:"universal-large",width:1024,height:600,shape:"rect"},
 {family:"universal-large",width:600,height:400,shape:"rect"},
 {family:"universal-small",width:320,height:240,shape:"rect"},
 {family:"universal-small",width:256,height:144,shape:"rect"},
 {family:"universal-small",width:172,height:640,shape:"rect"},
 {family:"universal-small",width:640,height:172,shape:"rect"},
 {family:"universal-small",width:360,height:360,shape:"round"},
 {family:"universal-small",width:240,height:240,shape:"round"},
 {family:"cnc",width:800,height:480,shape:"rect"},
] as const;
const states=[
 ["Idle","No alarms reported"],
 ["Unknown","Alarm status unavailable"],["unknown","Alarm status unavailable"],
 ["UNKNOWN","Alarm status unavailable"],["UnKnOwN","Alarm status unavailable"]
] as const;
const snapshot:MachineSnapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},job:{state:"idle"},alarms:[]};
let records:unknown[]=[];
let errors:unknown[]=[];
for(const v of viewports) for(const [path,destination] of [["alarms.yaml","alarms"],["health-center.yaml","health"]] as const) {
 let driver:Driver|undefined;
 try {
  driver=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width:v.width,height:v.height,shape:v.shape,orientation:v.height>v.width?"portrait":"landscape"}});
  driver.send({kind:"machine_snapshot",snapshot});
  await load_controller_screen(driver,v.family,path,`shared/machine-v1/diagnostics/${destination}.yaml`);
  for(const [index,[machine_state,expected]] of states.entries()) {
   const effects=driver.send({kind:"machine_snapshot",snapshot:{...snapshot,machine_state,timestamp:1001+index}});
   const nodes=frame(effects).nodes;
   const relevant=nodes.filter(n=>typeof n.text==="string"&&(n.text.includes("alarms reported")||n.text.includes("Alarm status unavailable")));
   const machineRequests=effects.filter(e=>e.kind==="machine_request").length;
   records.push({family:v.family,size:[v.width,v.height],shape:v.shape,path,machine_state,expected,observed:relevant.map(n=>({id:n.id,text:n.text})),machineRequests,passed:relevant.some(n=>n.text===expected)&&!relevant.some(n=>n.text!==expected)&&machineRequests===0});
  }
 }catch(error){errors.push({family:v.family,size:[v.width,v.height],shape:v.shape,path,error:String(error)})}
 finally{driver?.runtime.dispose();}
}
const after=await hashes();
const stable=JSON.stringify(before)===JSON.stringify(after);
const rr=records as {passed:boolean}[];
const summary={scope:"existing engine and compiler artifacts + actual current authored YAML; source-to-binary freshness not established; deterministic in-memory measurement, not visual or physical input",expectedCaseCount:viewports.length*2*states.length,actualCaseCount:rr.length,passed:rr.filter(r=>r.passed).length,failed:rr.filter(r=>!r.passed).length,routeErrors:errors.length,inputsStable:stable,inputs:before,records,errors};
console.log(JSON.stringify(summary,null,2));
if(!stable||errors.length||rr.length!==summary.expectedCaseCount||summary.failed>0)process.exitCode=1;
