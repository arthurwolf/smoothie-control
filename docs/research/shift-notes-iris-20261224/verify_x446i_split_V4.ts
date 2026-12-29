import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,screen,encode} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const p='docs/research/shift-notes-iris-20261224/X446I-cloud-identity-20261229/';
const paths=[p+'spindles-split-candidate.yaml',p+'spindle-indexed-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async x=>[x,createHash('sha256').update(await Bun.file(new URL(x,root)).bytes()).digest('hex')])))}
const before=await hashes(),list=await Bun.file(new URL(paths[0],root)).bytes(),detail=await Bun.file(new URL(paths[1],root)).bytes();
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const device=(id:string,label:string,unit='rpm')=>({kind:'spindle',id,label,unit,role:'spindle',controllable:true});
const A=device('fixture-spindle-a','Fixture A','normalized'),B=device('fixture-spindle-b','Fixture B'),C=device('fixture-spindle-c','Fixture C');
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
for(const [width,height,shape] of sizes){
 let d:Driver|undefined;try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 let ts=1000;
 const snap=(devices:any[],spindle=true)=>({session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:++ts,status_observed_at:ts,capabilities:{set_output:false},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',spindle,cnc:true,spindle_output:A.id,spindle_unit:A.unit,devices,tool_count:1,unmapped_count:0}} as any);
 safe(d.send({kind:'machine_snapshot',snapshot:snap([])}));
 const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'spindles.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No selector content');
 let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:list})));
 const update=(devices:any[],flag=true)=>{const e=safe(d!.send({kind:'machine_snapshot',snapshot:snap(devices,flag)}));if(e.some(x=>x.kind==='read_content'))throw Error('Automatic route from profile change');f=frame(e);return f};
 const rows=()=>f.nodes.filter(n=>n.kind==='button'&&n.text?.startsWith('Fixture '));
 for(const count of [0,1,2,16,17]){
  const devices=Array.from({length:count},(_,i)=>device('fixture-'+i,'Fixture '+i));
  update(devices);const got=rows().map(n=>n.text);
  // Ordered visible scene nodes only. No claim of actual viewport pixels or physical scroll.
  if(got.length!==Math.min(16,count)||got.some((s,i)=>s!=='Fixture '+i))throw Error('row count/order '+JSON.stringify({count,got}));
  records.push({width,height,shape,case:'list-count',count,rows:got,external:0});
 }
 update([A,B],false);if(rows().length)throw Error('false spindle flag admitted rows');
 records.push({width,height,shape,case:'false-profile',rows:rows().length,external:0});
 update([A,B,C]); const chosen=rows().find(n=>n.text==='Fixture B');if(!chosen||!chosen.interaction.enabled)throw Error('Missing expected row');
 const e=safe(d.send({kind:'input',event:{kind:'focus',node_id:chosen.id,source:'button',repeat:false,timestamp:d.now+1}}));if(e.some(x=>x.kind==='render'))f=frame(e);
 if(!f.nodes.some(n=>n.id===chosen.id&&n.interaction.focused))throw Error('focus lost before selection');
 const a=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}}));const r=a.filter(x=>x.kind==='read_content');if(r.length!==1||r[0].path!=='spindle-indexed.yaml')throw Error('wrong destination');
 f=frame(safe(d.send({kind:'content_loaded',key:r[0].key,path:r[0].path,bytes:detail})));
 const identity=f.screen_instance_id;
 const read=()=>({screen:f.screen_instance_id,mapping:f.nodes.find(n=>[A.id,B.id,C.id].includes(n.text??''))?.text??null,precisionDefault:f.nodes.some(n=>n.kind==='button'&&['Spindle RPM','Spindle 0–1'].includes(n.text??'')),visibleText:f.nodes.filter(n=>n.text).map(n=>[n.id,n.text]),buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled})),warning:f.nodes.some(n=>n.text?.includes('Spindle selection changed'))});
 const selected=read();if(selected.mapping!==B.id||selected.precisionDefault||selected.warning)throw Error('initial mapping invalid '+JSON.stringify(selected));
 const closed=(r:ReturnType<typeof read>)=>r.warning&&r.mapping===null&&!r.precisionDefault&&r.buttons.every(n=>['Back','Stop','Home'].includes(n.text??''))&&r.buttons.some(n=>n.text==='Back')&&r.buttons.some(n=>n.text==='Stop'||n.text==='Home');
 update([A,C,B]);const reordered=read();
 update([A]);const removed=read();
 update([A,B,C]);const restored=read();
 if([reordered,removed,restored].some(r=>r.screen!==identity||!closed(r)))throw Error('Not fail closed '+JSON.stringify({reordered,removed,restored}));
 const back=f.nodes.find(n=>n.text==='Back'&&n.kind==='button');if(!back)throw Error('Back missing');
 let z=safe(d.send({kind:'input',event:{kind:'focus',node_id:back.id,source:'button',repeat:false,timestamp:d.now+1}}));if(z.some(x=>x.kind==='render'))f=frame(z);
 z=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}}));f=frame(z);
 const newPick=rows().find(n=>n.text==='Fixture B');if(!newPick)throw Error('Back did not restore list');
 z=safe(d.send({kind:'input',event:{kind:'focus',node_id:newPick.id,source:'button',repeat:false,timestamp:d.now+1}}));if(z.some(x=>x.kind==='render'))f=frame(z);
 z=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}}));const rq=z.find(x=>x.kind==='read_content'&&x.path==='spindle-indexed.yaml');if(!rq)throw Error('fresh reselect wrong route');
 f=frame(safe(d.send({kind:'content_loaded',key:rq.key,path:rq.path,bytes:detail})));const reselected=read();if(reselected.mapping!==B.id||reselected.warning)throw Error('fresh reselect failed '+JSON.stringify(reselected));
 records.push({width,height,shape,case:'identity-change',selected,reordered,removed,restored,reselected,external:0});

 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Original astra-446-2 isolated fail-closed candidate spindle identity, passive synthetic profiles only. set_output=false; navigation only, no spindle action, hardware or visual proof. Observed violation separate from fixture errors.',before,stable,records,errors},null,2));if(errors.length||records.length!==42||!stable)process.exitCode=1;
