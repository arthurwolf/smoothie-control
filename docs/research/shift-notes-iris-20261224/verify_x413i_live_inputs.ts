import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X413I-cloud-live-inputs-20261229/live-inputs.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const base={probe:'open',door:'closed',coolant:'off',light:'off'};
const cases=[['negative-state',base],['positive-state',{probe:'triggered',door:'open',coolant:'on',light:'on'}],['missing',{}],['null',{probe:null,door:null,coolant:null,light:null}],['unknown',{probe:'unknown',door:'unknown',coolant:'unknown',light:'unknown'}],['mixed',{probe:'triggered',door:'unknown',coolant:null,light:'off'}],['probe-off-profile',base],['unsupported-scalar',{probe:false,door:0,coolant:false,light:0}]] as const;
for(const [width,height,shape] of sizes)for(const [mode,add] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],cnc:true,probe:mode!=='probe-off-profile'},...add} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'live-inputs.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const labels=f.nodes.filter(n=>n.kind==='text'&&['Probe','Door','Coolant','Light'].includes(n.text??''));
  const nodes=labels.map(n=>({label:n.text,id:n.id,value:f.nodes.find(m=>m.id==='n'+(Number(n.id.slice(1))+1))?.text??null}));
  records.push({width,height,shape,mode,nodes,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-413-1 four live input reported values only, no Refresh or other action, typed and unsupported scalar fixture observations',before,stable,records,errors},null,2));if(errors.length||records.length!==48||!stable)process.exitCode=1;
