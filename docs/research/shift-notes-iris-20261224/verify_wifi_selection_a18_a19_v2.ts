import {createHash} from "node:crypto";
import {COMPONENT_REGISTRY,type CoreEffect} from "../../../packages/contracts/src/index.ts";
import {config,Driver,frame,deliver_authored,request_controller_screen} from "../../../packages/core/src/test/runtime_helpers.ts";
const root=new URL("../../../",import.meta.url);
const paths=["examples/interface-sets/printer/home.yaml","examples/interface-sets/printer/settings.yaml","examples/shared-screens/device-v1/responsive/wifi.yaml","examples/shared-screens/device-v1/responsive/wifi-networks.yaml","packages/core/generated/engine.mjs","packages/core/generated/screen_compiler.wasm","packages/core/src/test/runtime_helpers.ts"];
async function hashes(){const ret:Record<string,string>={};for(const p of paths)ret[p]=createHash("sha256").update(await Bun.file(new URL(p,root)).bytes()).digest("hex");return ret;}
const before=await hashes(),records:unknown[]=[],errors:unknown[]=[];
const sizes=[[480,480,"rect"],[800,480,"rect"],[1280,720,"rect"],[480,800,"rect"],[320,240,"rect"],[256,144,"rect"],[640,172,"rect"],[172,640,"rect"],[360,360,"round"],[240,240,"round"]] as const;
for(const [width,height,shape] of sizes)for(const secure of [false,true]){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:"two_button",viewport:{...config().viewport,width,height,shape,orientation:height>width?"portrait":"landscape"}});
  const driver=d;
  driver.send({kind:"machine_snapshot",snapshot:{session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:"idle"}}});
  driver.send({kind:"host_root_changed",root:"settings",value:{wifi:{enabled:true,ssid:"",password:""}}});
  driver.send({kind:"host_root_changed",root:"network",value:{state:"disconnected",scanning:false}});
  let v=frame(await deliver_authored(driver,request_controller_screen(driver,"printer","home.yaml")));
  const writes:unknown[]=[],external:unknown[]=[],keyboard:unknown[]=[];
  const update=(e:readonly CoreEffect[])=>{writes.push(...e.filter(x=>x.kind==="setting_write"));external.push(...e.filter(x=>x.kind==="machine_request"));keyboard.push(...e.filter(x=>String(x.kind).includes("keyboard")));if(e.some(x=>x.kind==="render"))v=frame(e);return e};
  const details=()=>v.nodes.filter(n=>n.kind==="text"||n.kind==="button"||n.kind==="text_input").map(n=>({id:n.id,label:n.a11y.label,text:n.text,bounds:n.bounds,clip:n.clip,enabled:n.interaction.enabled}));
  const activate=(id:string)=>{update(driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"keyboard",repeat:false,timestamp:driver.now+1}}));return update(driver.send({kind:"input",event:{kind:"activate",source:"button",repeat:false,timestamp:driver.now+1}}))};
  const open=async(label:string)=>{const n=v.nodes.find(n=>n.kind==="button"&&n.a11y.label===label);if(!n?.interaction.enabled)throw Error("No "+label);const q=activate(n.id).find(e=>e.kind==="read_content");if(!q||q.kind!=="read_content")throw Error("No route "+label);update(await deliver_authored(driver,q));return q.path};
  const settings=await open("Interface settings and machine health"),wifi=await open("Wi-Fi setup"),wifiBefore=details();
  const scan=await open("Scan");
  update(driver.send({kind:"host_root_changed",root:"network",value:{state:"disconnected",scanning:true}}));const scanning=details();
  update(driver.send({kind:"host_root_changed",root:"network",value:{state:"disconnected",scanning:false,networks:[{ssid:"WorkshopFixture",secure:true,rssi:-47},{ssid:"GuestFixture",secure:false,rssi:-53}]}}));const listed=details();
  activate(secure?"network_slot_0":"network_slot_1");const selected=details(),returnFocus=v.focus_id;const expected=secure?"wifi_password":"wifi_connect";
  // These are synthetic settings and host observations only. No connect request, credentials or host dispatch.
  update(driver.send({kind:"host_root_changed",root:"settings",value:{wifi:{enabled:true,ssid:secure?"WorkshopFixture":"GuestFixture",password:""}}}));
  update(driver.send({kind:"host_root_changed",root:"network",value:{state:"disconnected",scanning:false,requires_password:secure,error:secure?"Enter the network password":""}}));
  const settled=details();
  records.push({width,height,shape,secure,settings,wifi,scan,wifiBefore,scanning,listed,selected,returnFocus,expected,settled,settledFocus:v.focus_id,writes,external,keyboard,returnPath:driver.runtime.get_snapshot().screen_path});
 }catch(e){errors.push({width,height,shape,secure,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:"Actual authored Wi-Fi selection and focus, synthetic settings effects intercepted, no network or host requests; host message synthetic and not proof actual adapter text.",before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
