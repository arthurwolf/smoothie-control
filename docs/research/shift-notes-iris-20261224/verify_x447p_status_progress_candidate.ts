import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X447P-cloud-job-progress-20261229/status-progress-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const p=(value:number|null,unit='percent',validity='known')=>({value,unit,validity,observed_at:1000});
const cases=[{name:'zero',percent:p(0)},{name:'100',percent:p(100)},{name:'fraction',percent:p(37.5)},{name:'negative',percent:p(-1)},{name:'oversize',percent:p(101)},{name:'wrong-unit',percent:p(40,'rpm')},{name:'stale',percent:p(50,'percent','stale')},{name:'unknown',percent:p(50,'percent','unknown')},{name:'null',percent:p(null)},{name:'missing'}];
for(const [width,height,shape] of sizes)for(const c of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};
  const s={session_id:1,connection_state:'connected',machine_state:'Run',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'running',...('percent' in c?{percent:c.percent}:{})}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s},3000));
  const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'status.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No status screen');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));const id=width===256?'n33':'n34';
  records.push({width,height,shape,case:c.name,label:f.nodes.find(n=>n.id===id)?.text??null,progress:f.nodes.filter(n=>n.id===id+'-progress'||n.id.startsWith(id+'-progress.')).map(n=>({id:n.id,value:n.value,kind:n.kind,bounds:n.bounds,clip:n.clip})),buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text})),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-447-3 percent text/graphic only, passive native WASM synthetic job observations; no refresh, motion or command.',before,stable,records,errors},null,2));if(errors.length||records.length!==60||!stable)process.exitCode=1;
