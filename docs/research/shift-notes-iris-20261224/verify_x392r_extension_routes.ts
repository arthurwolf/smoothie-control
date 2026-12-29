import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X392R-cloud-extension-routes-20261229/extensions.yaml','docs/research/shift-notes-iris-20261224/X392R-cloud-extension-routes-20261229/settings.yaml','docs/research/shift-notes-iris-20261224/X392R-cloud-extension-routes-20261229/tune.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const routes=[['All tasks','workspace-guide.yaml'],['Status','status.yaml'],['Files','jobs.yaml'],['All preparation','prepare.yaml'],['Motion / offsets','motion.yaml'],['Peripherals','peripherals.yaml'],['Tune','tune.yaml'],['Settings','settings.yaml']];
const route=(label:string)=>label==='Installed peripherals'?'peripherals.yaml':routes.find(x=>x[0]===label)?.[1];
for(const [width,height,shape] of sizes)for(const [label,target] of routes){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],cnc:true}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'extensions.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const rows=f.nodes.filter(n=>n.kind==='button'&&route(n.text??''));const expected=routes.map(x=>x[1]);if(JSON.stringify(rows.map(n=>route(n.text!)))!==JSON.stringify(expected))throw Error('Route order/filter wrong '+JSON.stringify(rows.map(n=>[n.id,n.text])));
  const pick=rows.find(n=>route(n.text!)===target);if(!pick)throw Error('Missing target');
  const e=passive(d.send({kind:'input',event:{kind:'focus',node_id:pick.id,...key()}}));if(e.some(x=>x.kind==='render'))f=frame(e);if(f.focus_id!==pick.id)throw Error('Focus missing');
  const next=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(next.length!==1||next[0].path!==target)throw Error('Wrong route '+JSON.stringify(next));
  let actualBack:null|boolean=null;
  if(['settings.yaml','tune.yaml'].includes(target)){
   const dest=frame(passive(d.send({kind:'content_loaded',key:next[0].key,path:next[0].path,bytes:await Bun.file(new URL(paths[target==='settings.yaml'?1:2],root)).bytes()})));if(!dest.nodes.length)throw Error('No destination frame');
   f=frame(passive(d.send({kind:'input',event:{kind:'back',...key()}})));actualBack=f.focus_id===pick.id&&JSON.stringify(f.nodes.filter(n=>n.kind==='button'&&route(n.text??'')).map(n=>route(n.text!)))===JSON.stringify(expected);
   if(!actualBack)throw Error('Back did not restore extensions');
  }
  records.push({width,height,shape,actualBack,label:pick.text,expected:target,actual:next[0].path,visible:rows.map(n=>n.text),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,label,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-392-1 eight extension navigation requests and exact Settings/Tune frame+Back, no device action; direct entry, not draft restoration',before,stable,records,errors},null,2));if(errors.length||records.length!==48||!stable)process.exitCode=1;
