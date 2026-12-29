import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X311J-cloud-home-job-routes-20261229/home.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const active=['starting','paused','suspended','cancelling','pause_requested','resume_requested'];
for(const [width,height] of [[800,480],[1024,600],[1280,720],[1440,900]])for(const state of [...active,'selected','unknown','failed','complete']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape:'rect',orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
 const m=state==='paused'?'Hold':state==='starting'?'Run':'Idle';
 passive(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:m,timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state},interface_profile:{status:'ready',source:'synthetic',devices:[],cnc:true}} as any}));
 const q=passive(d.send({kind:'start',interface_id:'universal-large',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
 const expected=active.includes(state)?'home-current-job-active':'home-current-job';
 const jobs=f.nodes.filter(n=>['home-current-job','home-current-job-active'].includes(n.id));if(jobs.length!==1||jobs[0].id!==expected||!jobs[0].interaction.enabled)throw Error('Job route visibility '+JSON.stringify(jobs.map(n=>[n.id,n.interaction])));
 const peers=f.nodes.filter(n=>['home-choose-file','home-move-axes'].includes(n.id));if(peers.length!==2)throw Error('Peer route hidden');
 const x=passive(d.send({kind:'input',event:{kind:'focus',node_id:expected,...key()}}));if(x.some(e=>e.kind==='render'))f=frame(x);if(f.focus_id!==expected)throw Error('Focus missing');
 const reads=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(reads.length!==1||reads[0].path!=='job.yaml')throw Error('Wrong target '+JSON.stringify(reads));
 records.push({width,height,state,expected,actual:jobs[0].id,label:jobs[0].text,peers:peers.map(x=>x.id),target:reads[0].path,externalForwarded:0});
 }catch(e){errors.push({width,height,state,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original large Home mutually exclusive Job routes, previously untested transitional/nonactive states only; no destination load, machine operation, or setting write.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==40)process.exitCode=1;
