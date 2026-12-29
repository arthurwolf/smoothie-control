import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X395T-cloud-filament-observation-20261229/filament.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
paths.push('docs/research/shift-notes-iris-20261224/X395T-cloud-filament-observation-20261229/filament-candidate.yaml');
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const obs=(value:any,unit='celsius',validity='known')=>({value,unit,validity,observed_at:1000});
const cases=[['zero',obs(0),obs(0)],['fractional',obs(21.125),obs(23.75)],['measured-missing',null,obs(23.75)],['target-missing',obs(21.125),null],['measured-stale',obs(21.125,'celsius','stale'),obs(23.75)],['target-stale',obs(21.125),obs(23.75,'celsius','stale')],['measured-unit',obs(21.125,'rpm'),obs(23.75)],['target-unit',obs(21.125),obs(23.75,'rpm')],['profile-unit',obs(21.125),obs(23.75)],['remapped',obs(21.125),obs(23.75)],['unmapped',obs(21.125),obs(23.75)]];
for(const variant of ["before","candidate"])for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [mode,m,t] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const key=mode==='remapped'?'special':'hotend';
 const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{...(m?{[key]:m}:{}),...(mode==='remapped'?{hotend:obs(999)}:{})},targets:{...(t?{[key]:t}:{}),...(mode==='remapped'?{hotend:obs(888)}:{})},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],printer:true,extruder:true,tool_count:1,hotend_output:mode==='unmapped'?'':key,hotend_unit:mode==='profile-unit'?'rpm':'celsius'}};
 passive(d.send({kind:'machine_snapshot',snapshot:s as any}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'filament.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:variant==='before'?bytes:await Bun.file(paths[3]).bytes()})));
 const nodes=f.nodes.filter(n=>n.kind==='text'&&(/°C|Stale|No reading|Not mapped|Wrong unit|Measured|Reported target|^Target$/.test(n.text??''))).map(n=>({id:n.id,text:n.text??null,label:n.a11y?.label??null}));
 records.push({variant,width,height,shape,mode,nodes,externalForwarded:0});
 }catch(e){errors.push({variant,width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Read-only filament measured and reported target data, no heat, filament, or command',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==132)process.exitCode=1;
