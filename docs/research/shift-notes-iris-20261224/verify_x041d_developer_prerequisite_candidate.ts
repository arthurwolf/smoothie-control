import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X041D-cloud-developer-prerequisite-20261229';
const paths=[dir+'/disarming-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 let ts=1000;
 const snap=(connection_state:string,validity?:string)=>({session_id:1,connection_epoch:1,connection_state,machine_state:'Idle',timestamp:++ts,status_observed_at:ts,capabilities:{},axes:validity?{X:{value:0,unit:'mm',validity,observed_at:ts}}:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready'}} as any);
 passive(d.send({kind:'machine_snapshot',snapshot:snap('connected','known')}));
 const n=passive(d.send({kind:'start',interface_id:'trigger-examples',entry_screen:'disarming.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 let f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 for(const local of [true,false,true]){
 if(local===false || records.filter(r=>r.width===width&&r.height===height).length===12){
 const key=local?'restore_prerequisite':'remove_prerequisite';
 const focus=frame(passive(d.send({kind:'input',event:{kind:'focus',node_id:key,source:'button',timestamp:d.now+1,repeat:false}})));
 if(focus.focus_id!==key)throw Error('Local demo focus unavailable '+key);
 f=frame(passive(d.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d.now+1,repeat:false}})));
 }
 for(const [connection,validity] of [['connected','known'],['connected','unknown'],['connected','stale'],['connected',undefined],['disconnected','known'],['disconnected',undefined]] as const){
 f=frame(passive(d.send({kind:'machine_snapshot',snapshot:snap(connection,validity)})));
 const expected=local&&connection==='connected'&&validity==='known';
 const arm=f.nodes.find(n=>n.id==='arm')?.interaction?.enabled;
 const hint=f.nodes.find(n=>n.id==='prerequisite_hint')?.text??null;
 records.push({width,height,shape,local,connection,validity:validity??null,expected,arm,hint,externalForwarded:0});
 if(arm!==expected||Boolean(hint)===expected)errors.push({width,height,shape,local,connection,validity,expected,arm,hint});
 }
 }
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Standalone developer example, synthetic machine snapshots and local prerequisite toggle only. Never activate Arm, no real operation or transport.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==108)process.exitCode=1;
