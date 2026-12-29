import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X416P-cloud-host-power-20261229/live-power-exact.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const v=(value:number,unit='volt',validity='known',observed_at=1000)=>({value,unit,validity,observed_at});const a=(value:number,unit='ampere',validity='known',observed_at=1000)=>({value,unit,validity,observed_at});
const cases=[{name:'zero',power:{state:'off',voltage:v(0),current:a(0)}},{name:'on-precision',power:{state:'on',voltage:v(24.12345),current:a(0.12345)}},{name:'unknown-state',power:{state:'unknown',voltage:v(12),current:a(2)}},{name:'voltage-missing',power:{state:'on',current:a(2)}},{name:'current-missing',power:{state:'on',voltage:v(0)}},{name:'wrong-v-unit',power:{state:'on',voltage:v(24,'ampere'),current:a(0)}},{name:'wrong-a-unit',power:{state:'on',voltage:v(24),current:a(0,'volt')}},{name:'negative-v',power:{state:'off',voltage:v(-1),current:a(0)}},{name:'negative-a',power:{state:'off',voltage:v(0),current:a(-1)}},{name:'upper-bound',power:{state:'on',voltage:v(1000),current:a(1000)}},{name:'oversize',power:{state:'on',voltage:v(1000.1),current:a(1001)}},{name:'stale-v-valid-age',now:123456789,power:{state:'on',voltage:v(24,'volt','stale',1000),current:a(0)}},{name:'stale-a-future',power:{state:'off',voltage:v(0),current:a(24,'ampere','stale',999999)}},{name:'stale-v-zero-clock',power:{state:'off',voltage:v(24,'volt','stale',0),current:a(0)}},{name:'missing-power'}];
for(const [width,height,shape] of sizes)for(const c of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('Unexpected external effect discarded');return e;};
  const now=c.now??3000; const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:now,status_observed_at:now,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...('power' in c?{power:c.power}:{})}as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s},now));
  const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'live-power.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No screen');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));const ids=width===256?['n9','n12','n15']:['n10','n13','n16'];
  records.push({width,height,shape,case:c.name,observations:f.nodes.filter(n=>ids.some(id=>n.id===id||n.id.startsWith(id+'.'))).map(n=>({id:n.id,text:n.text,kind:n.kind,bounds:n.bounds,clip:n.clip})),buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text})),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Actual passive native WASM host-power display only, original astra-416-2/3 behavioral subclauses; no device, outputs or refresh activation.',before,stable,records,errors},null,2));if(errors.length||records.length!==90||!stable)process.exitCode=1;
