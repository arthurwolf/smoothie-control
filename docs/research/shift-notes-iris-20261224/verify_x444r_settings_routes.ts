import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X444R-cloud-settings-routes-20261229/settings.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const routes=[['Health','health-center.yaml'],['Connection','connection.yaml'],['Interface','shared/device-v1/responsive/interfaces.yaml'],['Wi-Fi','shared/device-v1/responsive/wifi.yaml'],['Display and sound','shared/device-v1/responsive/display-settings.yaml'],['Input capabilities','shared/device-v1/responsive/input-capabilities.yaml'],['Ethernet','shared/device-v1/responsive/ethernet.yaml'],['Raspberry Pi Login','shared/device-v1/responsive/raspberry-login.yaml'],['Special presses','shared/gestures-v1/settings.yaml'],['All tasks','workspace-guide.yaml'],['Detect machine','discovery.yaml'],['Interface preferences','preferences.yaml'],['Tools and coordinates','machine-settings.yaml'],['Manual console','console.yaml'],['Diagnostics','diagnostics.yaml']];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const pi of [true,false,undefined])for(const [label,target] of routes.filter((r,i)=>pi===true||![6,7].includes(i))){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',capabilities:pi===undefined?{}:{target_pi:pi},viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
 passive(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[]}} as any}));
 const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'settings.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
 const rows=f.nodes.filter(n=>n.kind==='button'&&routes.some(r=>r[0]===n.text||r[0]===n.a11y?.label));const actual=rows.map(n=>routes.find(r=>r[0]===n.text||r[0]===n.a11y?.label)?.[0]);const expected=routes.filter((r,i)=>pi===true||![6,7].includes(i)).map(r=>r[0]);if(JSON.stringify(actual)!==JSON.stringify(expected))throw Error('Route visibility/order '+JSON.stringify(actual));
 const pick=rows.find(n=>n.text===label||n.a11y?.label===label);if(!pick)throw Error('Missing target');
 const e=passive(d.send({kind:'input',event:{kind:'focus',node_id:pick.id,...key()}}));if(e.some(x=>x.kind==='render'))f=frame(e);if(f.focus_id!==pick.id)throw Error('Focus missing');
 const reads=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(reads.length!==1||reads[0].path!==target)throw Error('Wrong target '+JSON.stringify(reads));
 records.push({width,height,shape,pi:pi??null,label,target,actual:reads[0].path,visible:actual,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,pi:pi??null,label,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Settings hub navigation requests only; no destination loaded, no setting writes or device operations',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==246)process.exitCode=1;
