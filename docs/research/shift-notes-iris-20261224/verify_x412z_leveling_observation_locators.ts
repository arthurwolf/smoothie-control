import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X412Z-cloud-leveling-observation-20261229/leveling.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const obs=(value:number,unit='mm',validity='known')=>({value,unit,validity,observed_at:3000});
const cases=[['zero',obs(0)],['negative',obs(-2.125)],['unknown',obs(5,'mm','unknown')],['stale',obs(5,'mm','stale')],['no-unit',obs(5,'')],['controller',obs(5,'controller_length')],['wrong-unit',obs(5,'rpm')],['no-reading',null],['remapped',obs(7.5)],['unmapped',obs(3)]];
for(const [width,height,shape] of sizes)for(const [mode,o] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const key=mode==='remapped'?'lift':'z';const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:o?{[key]:o}:{},machine_axes:{z:obs(111),lift:obs(111)},work_axes:{z:obs(222),lift:obs(222)},...(mode==='remapped'?{configured_axes:{Z:'lift'}}:mode==='unmapped'?{configured_axes:{X:'x'}}:{}),outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],printer:true}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'leveling.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const n=f.nodes.find(n=>n.kind==='text'&&n.text?.startsWith('Reported Z'));const nodes=f.nodes.filter(m=>m.id.startsWith('n10')||m.id.startsWith('n9')).map(m=>({id:m.id,text:m.text??null}));const value=n?.text??null;
  records.push({width,height,shape,mode,label:n?.text??null,value,nodes,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-412-2 leveling reported Z read-only display, synthetic distinct axis/work/machine frames; no operation',before,stable,records,errors},null,2));if(errors.length||records.length!==60||!stable)process.exitCode=1;
