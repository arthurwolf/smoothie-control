import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X453T-cloud-reported-tool-20261229/tools-reported-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const obs=(value:number,unit='index',validity='known')=>({value,unit,validity,observed_at:1000});
const cases=[{name:'zero',tool:obs(0)},{name:'known',tool:obs(2)},{name:'wrong-unit',tool:obs(2,'rpm')},{name:'fractional',tool:obs(1.5)},{name:'negative',tool:obs(-1)},{name:'stale',tool:obs(2,'index','stale')},{name:'unknown',tool:obs(2,'index','unknown')},{name:'missing'},{name:'disconnected',tool:obs(2),connection_state:'disconnected'}];
for(const [width,height,shape] of sizes)for(const c of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};
  const s={session_id:1,connection_state:c.connection_state??'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{tool:false},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...('tool' in c?{tool:c.tool}:{})} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s},3000));
  const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'tools.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No screen request');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  records.push({width,height,shape,case:c.name,text:f.nodes.filter(n=>n.kind==='text').map(n=>({id:n.id,text:n.text})),toolButtons:f.nodes.filter(n=>n.a11y.label?.startsWith('Select tool')).map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled})),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-453-5 reported tool read-only passive native WASM, tool authority false, no activation/commands.',before,stable,records,errors},null,2));if(errors.length||records.length!==54||!stable)process.exitCode=1;
