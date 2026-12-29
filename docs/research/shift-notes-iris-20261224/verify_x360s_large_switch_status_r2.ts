import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X360S-cloud-large-switch-status-20261229/candidate-r2.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const obs=(value:number,unit='switch',validity='known')=>({value,unit,validity,observed_at:3000});
const cases=[['zero',obs(0)],['positive',obs(1)],['stale',obs(1,'switch','stale')],['missing',null],['unit',obs(1,'rpm')],['negative',obs(-1)],['nonbinary',obs(.5)],['unknown',obs(1,'switch','unknown')],['read-only',obs(1)],['no-capability',obs(1)],['disconnected',obs(1)]] as const;
for(const [width,height,shape] of sizes)for(const [mode,o] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const id='fixture-aux';const s={session_id:1,connection_state:mode==='disconnected'?'disconnected':'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{set_output:false},axes:{},outputs:o?{[id]:o}:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[{id,kind:'switch',label:'Synthetic auxiliary',unit:'switch',role:'aux',controllable:mode!=='read-only'}],unmapped_count:0}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-large',entry_screen:'switches.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const nodes=f.nodes.filter(n=>n.id.includes('switch_')||n.id.includes('output_status')).map(n=>({id:n.id,kind:n.kind,text:n.text,value:(n as any).value,enabled:n.interaction?.enabled,whole:n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height}));
  records.push({width,height,shape,mode,nodes,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'X360S large interface mapped switch observation only, capabilities false, no physical device or activation',before,stable,records,errors},null,2));if(errors.length||records.length!==66||!stable)process.exitCode=1;
