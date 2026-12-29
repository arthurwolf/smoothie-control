import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url);
const src='examples/interface-sets/universal-small/job.yaml', candidate='docs/research/shift-notes-iris-20261224/X405-job-byte-evidence-candidate.yaml';
const paths=[src,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];


const obs=(value:number|null,validity='known',unit='byte')=>({value,validity,unit,observed_at:999});
const modes=[
 ['valid',obs(0),obs(100),1000,'Run','File · 0 / 100 B','File · 0 / 100 B'],
 ['wrong-progress-unit',obs(25,'known','percent'),obs(100),1000,'Run','File · 25 / 100 B','File position · No reading'],
 ['negative',obs(-1),obs(100),1000,'Run','File · -1 / 100 B','File position · No reading'],
 ['fraction',obs(3.5),obs(100),1000,'Run','File · 3.5 / 100 B','File position · No reading'],
 ['wrong-total-unit',obs(25),obs(50,'known','second'),1000,'Run','File · 25 / 50 B','File · 25 B'],
 ['invalid-total',obs(25),obs(-1),1000,'Run','File · 25 / -1 B','File · 25 B'],
 ['fraction-total',obs(25),obs(30.5),1000,'Run','File · 25 / 30.5 B','File · 25 B'],
 ['no-response',obs(25),obs(50),0,'Run','File · 25 / 50 B','File position · No reading'],
 ['stale',obs(25,'stale'),obs(100),1000,'Run','File position · Stale','File position · Stale'],
 ['missing',undefined,obs(100),1000,'Run','File position · No reading','File position · No reading'],
 ['hold',obs(25,'known','percent'),obs(100),1000,'Hold','Feed hold · file active','Feed hold · file active'],
] as const;
for(const [width,height,shape] of [[800,480,'rect'],[360,360,'round'],[300,300,'rect'],[256,144,'rect'],[240,240,'round'],[480,220,'rect'],[640,172,'rect']] as const)
for(const [mode,progress,total,timestamp,machine_state,oldText,newText] of modes){
 let controls:any;
 for(const ver of ['before','candidate']){
  let d:Driver|undefined;
  try{
   d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
   const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
   safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state,timestamp,status_observed_at:timestamp?999:undefined,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'running',path:'/sd/fixture.nc',progress,total,percent:obs(25,'known','percent')}} as any}));
   const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'job.yaml'})).find(e=>e.kind==='read_content');
   if(!q)throw Error('No source');
   const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(ver==='before'?src:candidate,root)).bytes()})));
   const bs=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label,enabled:n.interaction.enabled}));
   const pc=f.nodes.filter(n=>n.text==='25 %'||n.kind==='progress').map(n=>({id:n.id,text:n.text,kind:n.kind}));
   const stableControls={bs,pc};
   if(ver==='before')controls=stableControls;else if(JSON.stringify(stableControls)!==JSON.stringify(controls))throw Error('Action or percent identities/guards changed');
   const actual=f.nodes.find(n=>n.id==='playback_request_feedback');
   const wanted=ver==='before'?oldText:newText;
   if(actual?.text!==wanted)throw Error(JSON.stringify({mode,ver,wanted,actual:actual?.text,nodes:f.nodes.filter(n=>n.text).map(n=>[n.id,n.text])}));
   records.push({width,height,shape,mode,ver,wanted,actual:actual.text,geometry:{bounds:actual.bounds,clip:actual.clip},controls:stableControls,external:0});
  }catch(e){errors.push({width,height,shape,mode,ver,error:String(e)});}finally{d?.runtime.dispose();}
 }
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Actual isolated native passive Job byte observation guard; no device, movement, controls or percent override.',before,stable,records,errors},null,2));
if(!stable||errors.length||records.length!==154)process.exitCode=1;
