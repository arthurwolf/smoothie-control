import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X156P-cloud-lathe-progress-20261229/job.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const obs=(value:any,unit='second',validity='known')=>({value,unit,validity,observed_at:3000});
const cases=[...([0,59,60,3599,3600].map(v=>['second-'+v,obs(v),obs(v+1),obs(20,'percent'),'running'])),['left-missing',obs(60),null,obs(20,'percent'),'running'],['elapsed-missing',null,obs(60),obs(20,'percent'),'running'],['left-stale',obs(60),obs(60,'second','stale'),obs(20,'percent'),'running'],['elapsed-stale',obs(60,'second','stale'),obs(60),obs(20,'percent'),'running'],['negative',obs(-1),obs(-1),obs(-1,'percent'),'running'],['wrong-time-unit',obs(60,'rpm'),obs(60,'rpm'),obs(20,'percent'),'running'],['wrong-percent-unit',obs(60),obs(60),obs(20,'rpm'),'running'],['high-percent',obs(60),obs(60),obs(101,'percent'),'running'],['paused',obs(60),obs(70),obs(20,'percent'),'paused'],['zero-percent',obs(1),obs(2),obs(0,'percent'),'running'],['complete-percent',obs(1),obs(2),obs(100,'percent'),'running'],['missing-percent',obs(1),obs(2),null,'running'],['stale-percent',obs(1),obs(2),obs(26,'percent','stale'),'running'],['fraction-percent',obs(1),obs(2),obs(12.5,'percent'),'running']];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [mode,e,r,p,state] of cases)for(const withPath of [false,true]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const s={session_id:1,connection_state:'connected',machine_state:state==='paused'?'Hold':'Run',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state,path:withPath?'/sd/synthetic.nc':undefined,elapsed_s:e,remaining_s:r,percent:p},interface_profile:{status:'ready',source:'synthetic',devices:[],lathe:true}};
 passive(d.send({kind:'machine_snapshot',snapshot:s as any}));const q=passive(d.send({kind:'start',interface_id:'lathe',entry_screen:'job.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
 const nodes=f.nodes.filter(n=>n.id.startsWith('job_countdown')||n.id.endsWith('-progress')||n.kind==='progress'||n.kind==='text'&&(/Elapsed|Est\. left|Progress|[0-9]+:[0-9]+|No reading|Stale| %|Complete/.test(n.text??''))).map(n=>({id:n.id,text:n.text??null,label:n.a11y?.label??null}));
 records.push({width,height,shape,mode,withPath,nodes,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,withPath,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-156-3 lathe active reported progress and display only, synthetic state, no transport or operation',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==228)process.exitCode=1;
