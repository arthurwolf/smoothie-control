import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X390D-cloud-discovery-evidence-20261229/discovery-evidence-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const keys=['printer','cnc','laser','plotter','lathe','extruder','heated_bed','spindle','probe','fan'];
const features=(v:boolean)=>Object.fromEntries(keys.map(k=>[k,v]));
const cases=[{name:'all-true',profile:{status:'ready',source:'synthetic',...features(true)}},{name:'all-false',profile:{status:'ready',source:'synthetic',...features(false)}},{name:'partial',profile:{status:'ready',source:'synthetic',printer:true,cnc:false,fan:true,probe:false}},{name:'no-flags',profile:{status:'ready',source:'synthetic'}},{name:'missing-source',profile:{status:'ready',printer:true,cnc:false}},{name:'empty-source',profile:{status:'ready',source:'',printer:true,cnc:false}},{name:'loading',profile:{status:'loading',source:'synthetic',...features(true)}},{name:'error',profile:{status:'error',source:'synthetic',...features(true)}},{name:'missing'},{name:'unsupported',cap:false,profile:{status:'ready',source:'synthetic',...features(false)}}];
for(const [width,height,shape] of sizes)for(const c of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{'query.machine_config':c.cap??true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...('profile'in c?{interface_profile:{devices:[],...c.profile}}:{})}as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));
  const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'discovery.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No discovery screen');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  records.push({width,height,shape,case:c.name,text:f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text,kind:n.kind})),buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({text:n.text,enabled:n.interaction.enabled})),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Actual isolated discovery observation labels only, astra-390-1/2; no query activated, no controller/hardware or output.',before,stable,records,errors},null,2));if(errors.length||records.length!==60||!stable)process.exitCode=1;
