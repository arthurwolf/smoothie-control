import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X457W-cloud-active-system-20261229/work-offset.yaml','docs/research/shift-notes-iris-20261224/X457W-cloud-active-system-20261229/work-offset-stale-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),sources=await Promise.all(paths.slice(0,2).map(p=>Bun.file(new URL(p,root)).bytes())),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const obs=(value:number,unit='index',validity='known')=>({value,unit,validity,observed_at:3000});
const cases=[...Array.from({length:9},(_,i)=>['index-'+(i+1),obs(i+1)]),['zero',obs(0)],['fraction',obs(1.5)],['out-of-range',obs(10)],['stale',obs(2,'index','stale')],['unknown',obs(2,'index','unknown')],['missing',null],['wrong-unit',obs(2,'rpm')]];
for(const [width,height,shape] of sizes)for(const [mode,o] of cases)for(const version of [0,1]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...(o?{work_offset:o}:{}),interface_profile:{status:'ready',source:'synthetic',devices:[],cnc:true}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'work-offset.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:sources[version]})));
  const active=f.nodes.filter(n=>typeof n.text==='string'&&/^Active( system)?:/.test(n.text)).map(n=>({id:n.id,text:n.text}));const origin=f.nodes.filter(n=>n.kind==='button'&&typeof n.text==='string'&&/origin/i.test(n.text)).map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
  if(active.length!==1)throw Error('Expected one active observation '+JSON.stringify(active));
  records.push({width,height,shape,mode,version,active,origin,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'X457W original astra-457-1 active system stale wording comparison only; wrong-unit observation defect intentionally unresolved, no control activation and synthetic passive profile',before,stable,records,errors},null,2));if(errors.length||records.length!==192||!stable)process.exitCode=1;
