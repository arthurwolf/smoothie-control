import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from '../../../packages/contracts/src/index.ts';
import {decode_theme} from '../../../packages/core/src/index.ts';
import {config,Driver,frame,required} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X288R-cloud-axis-reference-20261229';
const paths=[dir+'/candidate.yaml',dir+'/theme.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const theme=required(decode_theme(await Bun.file(paths[1]).bytes(),DEFAULT_LIMITS));
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[480,220,'rect'],[360,360,'round'],[256,144,'rect'],[240,240,'round']] as const)for(const state of ['known_homed','known_unhomed','unknown','absent'])for(const validity of ['known','stale']) {
 const d=new Driver({registry:COMPONENT_REGISTRY,theme,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try {
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const m={value:5,unit:'mm',validity,observed_at:1000};const homed=state==='absent'?{}:{linear:state};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},configured_axes:{X:'linear'},axes:{linear:m},machine_axes:{linear:m},homed,outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',cnc:true,devices:[]}}} as any));
 const q=safe(d.send({kind:'start',interface_id:'universal-large',entry_screen:'axis-info.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No content');
 const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(paths[0]).bytes()})));
 const expected=state==='known_homed'?'Referenced':state==='known_unhomed'?'Not referenced':'Reference not reported';const n=f.nodes.find(n=>n.text===expected);if(!n)throw Error('Missing expected '+expected);
 records.push({width,height,shape,state,validity,expected,actual:n.text,id:n.id,kind:n.kind,whole:n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height,buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,label:n.text,enabled:n.interaction.enabled})),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,state,validity,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-288-4 actual passive axis homing/reference status independent of position validity; no action, no real machine.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==48)process.exitCode=1;
