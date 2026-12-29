import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X448R-cloud-stock-routes-20261229/stock.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const targets=[['Reference axes','homing.yaml'],['Tools','tools.yaml'],['Work origin','work-offset.yaml'],['Probe','probe.yaml'],['Choose file','jobs.yaml']];
for(const [width,height,shape] of sizes)for(const probe of [false,true])for(const [label,target] of targets.filter(x=>probe||x[0]!=='Probe')){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',cnc:true,probe,devices:[]}}as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'stock.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No stock screen');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));const rows=f.nodes.filter(n=>n.kind==='button'&&targets.some(x=>x[0]===n.text));
  if(rows.length!==(probe?5:4)||rows.some(n=>n.text==='Probe')!==probe)throw Error('Incorrect visible routes');const pick=rows.find(n=>n.text===label);if(!pick)throw Error('Missing '+label);
  const e=passive(d.send({kind:'input',event:{kind:'focus',node_id:pick.id,...key()}}));if(e.some(x=>x.kind==='render'))f=frame(e);if(f.focus_id!==pick.id)throw Error('Focus missing');
  const next=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(next.length!==1||next[0].path!==target)throw Error('Wrong path '+JSON.stringify(next.map(n=>n.path)));
  records.push({width,height,shape,probe,label,expected:target,actual:next[0].path,visibleRows:rows.map(n=>n.text),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,probe,label,target,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-448-1 stock direct-entry route request visibility only, actual native WASM; no new incoming detour, target content not loaded, no commands.',before,stable,records,errors},null,2));if(errors.length||records.length!==54||!stable)process.exitCode=1;
