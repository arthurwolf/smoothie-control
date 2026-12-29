import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X452I-cloud-tool-arguments-20261229/tool-detail-missing-argument-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const cases=[...['0','1','2','3','4','-1','01','oops',''].map(value=>({name:value||'empty',value})),{name:'omitted'}];
for(const [width,height,shape] of sizes)for(const c of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{tool:false},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},tool:{value:2,unit:'index',validity:'known',observed_at:1000}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));
  const open=screen('fixture',[{id:'open',kind:'button',text:'Open detail',events:{activate:[{kind:'navigate',target:'tool-detail.yaml',mode:'push',...('value'in c?{arguments:{tool:c.value}}:{})}]}}]as any);
  passive(d.load(open));passive(d.send({kind:'input',event:{kind:'focus',node_id:'open',...key()}}));
  const nav=passive(d.send({kind:'input',event:{kind:'activate',...key()}}));const q=nav.find(e=>e.kind==='read_content');
  if(!q){records.push({width,height,shape,case:c.name,stage:'navigation rejected',diagnostics:nav.filter(e=>e.kind==='diagnostic'),externalForwarded:0});continue}
  const loaded=passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes}));
  if(!loaded.some(e=>e.kind==='render')){records.push({width,height,shape,case:c.name,stage:'content rejected',diagnostics:loaded.filter(e=>e.kind==='diagnostic'),externalForwarded:0});continue}
  const f=frame(loaded);const text=f.nodes.filter(n=>n.kind==='text').map(n=>({id:n.id,text:n.text}));const requests=f.nodes.filter(n=>n.kind==='button'&&n.text?.startsWith('Request tool')).map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));records.push({width,height,shape,case:c.name,stage:'rendered',text,requests,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-452-3 parameter identity/visibility only, actual passive synthetic caller to actual tool-detail source, tool authority false and no Request activated.',before,stable,records,errors},null,2));if(errors.length||records.length!==60||!stable)process.exitCode=1;
