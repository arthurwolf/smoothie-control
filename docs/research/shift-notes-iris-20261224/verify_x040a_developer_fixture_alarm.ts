import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X040A-cloud-developer-local-alarm-20261229';
const paths=[dir+'/alarm-latching.yaml',dir+'/alarm-latching-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const variant of [0,1])for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const local of [false,true]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const n=passive(d.send({kind:'start',interface_id:'trigger-examples',entry_screen:'alarm-latching.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 let f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[variant]).bytes()})));
 if(local){const q=frame(passive(d.send({kind:'input',event:{kind:'focus',node_id:'raise',source:'button',timestamp:d.now+1,repeat:false}})));if(q.focus_id!=='raise')throw Error('Local raise unavailable');f=frame(passive(d.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d.now+1,repeat:false}})));}
 const snap={session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{},alarms:[{code:'SYNTHETIC',message:'Synthetic fixture alarm'}],job:{state:'idle'},interface_profile:{status:'ready'}} as any;
 for(const active of [true,false]){f=frame(passive(d.send({kind:'machine_snapshot',snapshot:{...snap,alarms:active?snap.alarms:[],timestamp:active?1000:1001}})));const banner=f.nodes.find(n=>n.id==='banner')?.text??f.nodes.find(n=>n.id==='banner.message')?.text??null;const ack=f.nodes.find(n=>n.id==='acknowledge')?.interaction?.enabled??null;const text=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text}));
 records.push({variant,width,height,shape,local,active,banner,ack,text,externalForwarded:0});}
 }catch(e){errors.push({variant,width,height,shape,local,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Synthetic fixture alarm observation only; local raise before injected snapshot if applicable; never acknowledge or bypass actual overlay.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==48)process.exitCode=1;
