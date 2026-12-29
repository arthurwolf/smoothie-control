import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url);
const paths=['examples/interface-sets/printer/job-review.yaml','docs/research/shift-notes-iris-20261224/X244R-printer-reported-state-20261229/job-review-exact.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[1],root)).bytes(),records:any[]=[],errors:any[]=[];
if(before[paths[0]]!==before[paths[1]])throw Error('source custody mismatch');
const states={idle:'Idle',selected:'File selected',starting:'Starting',running:'Running',pause_requested:'Pausing',paused:'Paused',resume_requested:'Resuming',suspended:'Suspended',cancelling:'Cancelling',complete:'Complete',failed:'Failed',unknown:'Not reported'};
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
for(const [width,height,shape] of sizes)for(const [state,expected] of Object.entries(states)){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
  const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('External/passive guard '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
  safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state,path:'/sd/fixture.gcode'}} as any}));
  const q=safe(d.send({kind:'start',interface_id:'printer',entry_screen:'job-review.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const list=f.nodes.map(n=>({id:n.id,kind:n.kind,text:n.text,layout:{bounds:n.bounds,clip:n.clip},enabled:n.interaction.enabled,a11y:n.a11y?.label}));
  const label=list.filter(n=>n.text==='Reported job state'||n.text==='Reported state'||n.text==='State');
  const value=list.filter(n=>n.text===expected);
  records.push({width,height,shape,state,expected,label,value,other:list.filter(n=>n.kind==='button'||n.text?.includes('Job state not reported')||n.text?.includes('fixture.gcode')),external:0});
 }catch(e){errors.push({width,height,shape,state,error:String(e)})}finally{d?.runtime.dispose()}
}
const after=await hashes(),stable=JSON.stringify(before)===JSON.stringify(after);
console.log(JSON.stringify({scope:'Actual passive native printer job review, reported state mapping and inline label; direct entry only; no machine action activation; baseline diagnostic',before,after,stable,records,errors},null,2));if(errors.length||records.length!==72||!stable)process.exitCode=1;
