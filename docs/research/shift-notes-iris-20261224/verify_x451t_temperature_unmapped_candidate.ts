import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X451T-cloud-temperature-observations-20261229/temperature-observation-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const obs=(value:number,unit='celsius',validity='known')=>({value,unit,validity,observed_at:1000});
const measures=[['known',obs(24.125)],['zero',obs(0)],['negative',obs(-2.5)],['stale',obs(24,'celsius','stale')],['wrong-unit',obs(24,'rpm')],['unknown',obs(24,'celsius','unknown')],['missing',null]] as const;
const targets=[['known',obs(50)],['zero',obs(0)],['stale',obs(50,'celsius','stale')],['wrong-unit',obs(50,'rpm')],['missing',null]] as const;
for(const [width,height,shape] of sizes)for(const unmapped of ['hotend','bed']){const measurement='known',target='known',m=obs(24.125),t=obs(50);
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};
  const hot='fixture-hot',bed='fixture-bed';const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{set_temperature:false},axes:{},outputs:{},temperatures:{...(m===null?{}:{[hot]:m}),[bed]:obs(18)},targets:{...(t===null?{}:{[hot]:t}),[bed]:obs(0)},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],extruder:true,heated_bed:true,hotend_output:unmapped==='hotend'?'':hot,bed_output:unmapped==='bed'?'':bed}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'temperature.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No temperature page');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));records.push({width,height,shape,unmapped,measurement,target,buttons,hotend:buttons.find(n=>n.text?.startsWith('Hotend'))?.text??null,bed:buttons.find(n=>n.text?.startsWith('Heated bed'))?.text??null,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,unmapped,measurement,target,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-451-1/4 measurement-versus-reported-target text only; actual passive native WASM synthetic mapped heaters, authority false and no button activated or real heater.',before,stable,records,errors},null,2));if(errors.length||records.length!==12||!stable)process.exitCode=1;
