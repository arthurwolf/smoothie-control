import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X200D-cloud-shared-prepare-detect-20261229';
const paths=[dir+'/candidate/prepare.yaml',dir+'/marlin-alias.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const status of [undefined,'unknown','loading','error','ready']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected external effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...(status?{interface_profile:{status,source:'synthetic',devices:[],printer:true}}:{})}} as any));
 const req=safe(d.send({kind:'start',interface_id:'marlin',entry_screen:'prepare.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const q=safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[1]).bytes()})).find(e=>e.kind==='read_content');if(!q||q.path!=='shared/machine-v1/common/prepare.yaml')throw Error('Shared alias did not resolve');const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(paths[0]).bytes()})));
 const nodes=f.nodes.filter(n=>n.id.startsWith('prepare-machine-unknown')||n.id==='prepare-detect').map(n=>({id:n.id,kind:n.kind,text:n.text??null,label:n.a11y?.label??null,enabled:n.interaction?.enabled??null,bounds:n.bounds,clip:n.clip}));
 const node=f.nodes.find(n=>n.id==='prepare-detect');let route:any=[],focus=null;
 if(node){const p=()=>({source:'button' as const,timestamp:d.now+1,repeat:false});const focused=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:node.id,...p()}})));focus=focused.focus_id;
 route=safe(d.send({kind:'input',event:{kind:'activate',...p()}})).filter(e=>e.kind==='read_content').map(e=>e.path);}
 records.push({width,height,shape,status:status??null,nodes,route,focus,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,status,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-200-3 exact Marlin alias to shared Prepare unknown/reading/error/ready alert and Detect machine route only; stop before discovery content, no transport.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==30)process.exitCode=1;
