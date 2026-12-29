import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url);
const src='examples/interface-sets/universal-small/live-job-time.yaml', candidate='docs/research/shift-notes-iris-20261224/X414-job-time-clock-candidate-V2.yaml';
const paths=[src,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];

const obs=(value:number|null,validity='known',unit='second')=>({value,validity,unit,observed_at:999});
const modes=[
 ['long',obs(3600),obs(3723),'paused','60m 00s','62m 03s','1:00:00','1:02:03'],
 ['large',obs(360123),obs(3661),'paused','6002m 03s','61m 01s','100:02:03','1:01:01'],
 ['short',obs(59),obs(3599),'paused','0m 59s','59m 59s','0m 59s','59m 59s'],
 ['zero',obs(0),obs(1),'paused','0m 00s','0m 01s','0m 00s','0m 01s'],
 ['stale',obs(3600,'stale'),obs(3661),'paused','Stale','61m 01s','Stale','1:01:01'],
 ['invalid',obs(-1),obs(3661,'known','byte'),'paused','No reading','No reading','No reading','No reading'],
 ['missing',undefined,obs(null),'paused','No reading','No reading','No reading','No reading'],
 ['running',obs(3600),obs(3723),'running','60m 00s','62m 03s','1:00:00','1:02:03'],
] as const;
for(const [width,height,shape] of [[800,480,'rect'],[360,360,'round'],[300,300,'rect'],[256,144,'rect'],[240,240,'round'],[480,220,'rect'],[640,172,'rect']] as const)
for(const [mode,elapsed_s,remaining_s,jobState,oldElapsed,oldRemaining,newElapsed,newRemaining] of modes){
 let controls:any;
 for(const ver of ['before','candidate']){
  let d:Driver|undefined;
  try {
   d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
   const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
   safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:999,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:jobState,elapsed_s,remaining_s}} as any}));
   const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'live-job-time.yaml'})).find(e=>e.kind==='read_content');
   if(!q)throw Error('No source');
   const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(ver==='before'?src:candidate,root)).bytes()})));
   const bs=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label,enabled:n.interaction.enabled}));
   if(ver==='before')controls=bs;else if(JSON.stringify(bs)!==JSON.stringify(controls))throw Error('Action identities/guards changed');
   const text=f.nodes.filter(n=>typeof n.text==='string').map(n=>n.text);
   const combined=text.includes('Elapsed 1:00:00')&&text.includes('1:02:03');
   const wanted=ver==='before'?[oldElapsed,oldRemaining]:[newElapsed,newRemaining];
   if(!(mode==='running'&&combined)&&!wanted.every(t=>text.includes(t)))throw Error(JSON.stringify({mode,ver,wanted,text}));
   const values=f.nodes.filter(n=>['n8','n9','n11','n12','n15','n16','n18','n19'].includes(n.id)&&typeof n.text==='string').map(n=>({id:n.id,text:n.text,bounds:n.bounds,clip:n.clip}));
if(ver==='candidate'&&(width===240||width===300)&&values.some(n=>JSON.stringify(n.bounds)!==JSON.stringify(n.clip)))throw Error('Compact reading clipped '+JSON.stringify(values));
records.push({width,height,shape,mode,ver,combined,wanted,text,values,buttons:bs,external:0});
  }catch(e){errors.push({width,height,shape,mode,ver,error:String(e)});}finally{d?.runtime.dispose();}
 }
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Actual isolated passive job timing, no operation/device; existing timing guard exact, long fallback clock comparison, combined existing component',before,stable,records,errors},null,2));
if(!stable||errors.length||records.length!==112)process.exitCode=1;
