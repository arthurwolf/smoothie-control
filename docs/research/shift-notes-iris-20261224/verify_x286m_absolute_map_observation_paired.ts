import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X286M-cloud-absolute-map-observation-20261229/absolute-move.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
paths.push('docs/research/shift-notes-iris-20261224/X286M-cloud-absolute-map-observation-20261229/absolute-move-candidate.yaml');
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const obs=(value:any,unit='mm',validity='known',observed_at=3000)=>({value,unit,validity,observed_at});
for(const variant of ["before","candidate"])for(const [width,height] of [[800,600],[1024,600],[1280,720],[1440,900]])for(const mode of ['valid','missing-limits','reversed','equal','invalid-frame','missing-frame','stale-frame','wrong-unit','stale-position','missing-position','different-times','out-of-bounds','zero','remapped']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape:'rect',orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const x=mode==='remapped'?'left':'x',y=mode==='remapped'?'fore':'y';
 const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},configured_axes:{X:x,Y:y},configured_axis_limits:mode==='missing-limits'?{}:{[x]:{min:mode==='reversed'?100:0,max:mode==='equal'?0:100},[y]:{min:0,max:100}},axes:{[x]:obs(12),[y]:obs(13)},machine_axes:{[x]:obs(50),[y]:obs(60)},work_axes:{...(mode==='missing-position'?{}:{[x]:obs(mode==='out-of-bounds'?150:mode==='zero'?0:10,mode==='wrong-unit'?'rpm':'mm',mode==='stale-position'?'stale':'known',mode==='different-times'?2999:3000)}),[y]:obs(mode==='zero'?0:20)},work_offset:mode==='missing-frame'?undefined:obs(mode==='invalid-frame'?10:1,'index',mode==='stale-frame'?'stale':'known'),outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],cnc:true}};
 passive(d.send({kind:'machine_snapshot',snapshot:{...s,status_work_axes:s.work_axes,status_machine_axes:s.machine_axes} as any}));const q=passive(d.send({kind:'start',interface_id:'universal-large',entry_screen:'absolute-move.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:variant==='before'?bytes:await Bun.file(paths[3]).bytes()})));
 const map=f.nodes.find(n=>n.id==='absolute_work_area');const nodes=f.nodes.filter(n=>n.kind==='text'&&/XY|Work system|travel limits|Absolute move/.test(n.text??'')).map(n=>({id:n.id,text:n.text??null}));records.push({variant,width,height,mode,map:map?{enabled:map.interaction.enabled}:null,nodes,externalForwarded:0});
 }catch(e){errors.push({variant,width,height,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Passive absolute map display, synthetic observations, all capabilities false/absent, no click/arm/request/operation',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==112)process.exitCode=1;
