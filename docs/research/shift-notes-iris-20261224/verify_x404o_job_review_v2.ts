import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X404O-cloud-job-review-observations-20261229/job-review-exact.yaml','docs/research/shift-notes-iris-20261224/X404O-cloud-job-review-observations-20261229/job-review-candidate-V2.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),sources=await Promise.all(paths.slice(0,2).map(p=>Bun.file(new URL(p,root)).bytes())),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const obs=(value:number,unit='index',validity='known')=>({value,unit,validity,observed_at:3000});
const cases=[...Array.from({length:9},(_,i)=>['offset-'+(i+1),obs(i===0?0:3),obs(i+1)]),['fraction',obs(1.5),obs(1.5)],['negative',obs(-1),obs(0)],['out-of-range',obs(3),obs(10)],['stale',obs(1,'index','stale'),obs(2,'index','stale')],['missing',null,null],['wrong-unit',obs(3,'rpm'),obs(2,'rpm')],['unknown',obs(3,'index','unknown'),obs(2,'index','unknown')],['host-zero',obs(0,'tool'),obs(1,'wcs')],['host-valid',obs(255,'tool'),obs(9,'wcs')],['host-fraction',obs(1.5,'tool'),obs(1.5,'wcs')],['cross-unit',obs(3,'wcs'),obs(2,'tool')],['host-stale',obs(3,'tool','stale'),obs(2,'wcs','stale')]];
for(const [width,height,shape] of sizes)for(const route of ['cnc','lathe'])for(const [mode,t,w] of cases)for(const version of [0,1]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'selected',path:'/fixture.gcode'},...(t?{tool:t}:{}),...(w?{work_offset:w}:{}),interface_profile:{status:'ready',source:'synthetic',devices:[],cnc:route==='cnc',lathe:route==='lathe'}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'job-review.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:sources[version]})));
  const labels=f.nodes.filter(n=>n.id.endsWith('.label')&&['Reported tool','Work system'].includes(n.text??''));
  const nodes=labels.map(n=>({id:n.id,label:n.text,value:f.nodes.find(m=>m.id===n.id.replace(/\.label$/,'.value'))?.text??null}));
  if(nodes.length!==2||nodes.some(n=>n.value===null))throw Error('Expected two observation rows '+JSON.stringify(nodes));
  records.push({width,height,shape,route,mode,version,nodes,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'X404O reported tool and work system in job review; synthetic passive, no start or action',before,stable,records,errors},null,2));if(errors.length||records.length!==504||!stable)process.exitCode=1;
