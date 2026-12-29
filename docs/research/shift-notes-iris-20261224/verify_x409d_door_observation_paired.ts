import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X409D-cloud-door-observation-20261229/laser-material.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
paths.push('docs/research/shift-notes-iris-20261224/X409D-cloud-door-observation-20261229/laser-material-candidate.yaml');
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
for(const variant of ["before","candidate"])for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const snap=(door:any,timestamp:number)=>({session_id:1,connection_state:'connected',machine_state:'Idle',timestamp,status_observed_at:timestamp,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},door,interface_profile:{status:'ready',source:'synthetic',devices:[],laser:true}});
 passive(d.send({kind:'machine_snapshot',snapshot:snap('open',3000) as any}));
 const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'laser-material.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:variant==='before'?bytes:await Bun.file(paths[3]).bytes()})));
 let t=3000;
 for(const mode of ['open','unknown','closed','missing','null','empty','unexpected','open']){
   if(mode==='empty'||mode==='unexpected'){
     try{passive(d.send({kind:'machine_snapshot',snapshot:snap(mode==='null'?null:mode==='empty'?'':'unrecognized',++t) as any}));records.push({variant,width,height,shape,mode,typedAccepted:true,externalForwarded:0})}
     catch(e){records.push({variant,width,height,shape,mode,typedAccepted:false,error:String(e),externalForwarded:0})}
     continue;
   }
   f=frame(passive(d.send({kind:'machine_snapshot',snapshot:snap(mode==='missing'?undefined:mode==='null'?null:mode,++t) as any})));
   const nodes=f.nodes.filter(n=>/^n[78]_door_light/.test(n.id)||['Open','Closed','No reading','Test fire unavailable'].includes(n.text??'')).map(n=>({id:n.id,text:n.text??null,label:n.a11y?.label??null,draw:n.draw??null}));
   records.push({variant,width,height,shape,mode,nodes,externalForwarded:0});
 }
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Passive enclosure status only, no laser operation, typed state transition and visible lamp',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==96)process.exitCode=1;
