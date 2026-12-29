import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,screen,encode} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const p='docs/research/shift-notes-iris-20261224/X446I-cloud-identity-20261229/';
const paths=[p+'spindles-split-candidate.yaml',p+'spindle-indexed-candidate.yaml',p+'spindle-exact.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async x=>[x,createHash('sha256').update(await Bun.file(new URL(x,root)).bytes()).digest('hex')])))}
const before=await hashes(),list=await Bun.file(new URL(paths[0],root)).bytes(),detail=await Bun.file(new URL(paths[1],root)).bytes(),original=await Bun.file(new URL(paths[2],root)).bytes();
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const device=(id:string,label:string,unit='rpm')=>({kind:'spindle',id,label,unit,role:'spindle',controllable:true});
const A=device('fixture-spindle-a','Fixture A','normalized'),B=device('fixture-spindle-b','Fixture B'),C=device('fixture-spindle-c','Fixture C');
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const warning=(f:any)=>f.nodes.some((n:any)=>n.text?.includes('Spindle selection changed'));
const mapping=(f:any)=>f.nodes.find((n:any)=>[A.id,B.id,C.id].includes(n.text??''))?.text??null;
const buttonRows=(f:any)=>f.nodes.filter((n:any)=>n.kind==='button').map((n:any)=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
const closed=(f:any)=>warning(f)&&mapping(f)===null&&buttonRows(f).every((n:any)=>['Back','Stop','Home'].includes(n.text??''))&&buttonRows(f).some((n:any)=>n.text==='Back');
const selected=(f:any,id:string)=>!warning(f)&&mapping(f)===id&&!buttonRows(f).some((n:any)=>['Spindle RPM','Spindle 0–1'].includes(n.text??''));
const normalized=(f:any)=>f.nodes.map((n:any)=>({id:n.id,kind:n.kind,text:n.text,a11y:n.a11y,bounds:n.bounds,clip:n.clip,interaction:n.interaction}));
for(const [width,height,shape] of sizes){
 const cases=['default-baseline','default-candidate','direct-index','selected-default','unit-change','session-change','profile-loss','profile-absent','profile-loading','flag-false','change-before-load'] as const;
 let baseline:any;
 for(const caseId of cases){let d:Driver|undefined;try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
  let ts=1000,session=1;
  const snap=(devices:any[]=[A,B,C],spindle=true,status='ready')=>({session_id:session,connection_epoch:session,connection_state:'connected',machine_state:'Idle',timestamp:++ts,status_observed_at:ts,capabilities:{set_output:false},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:status==='absent'?undefined:{status,source:'synthetic',spindle,cnc:true,spindle_output:A.id,spindle_unit:A.unit,devices,tool_count:1,unmapped_count:0}} as any);
  safe(d.send({kind:'machine_snapshot',snapshot:snap()}));
  const start=(path:string,bytes:Uint8Array)=>{const q=safe(d!.send({kind:'start',interface_id:'universal-small',entry_screen:path})).find(e=>e.kind==='read_content');if(!q)throw Error('No content');return frame(safe(d!.send({kind:'content_loaded',key:q.key,path:q.path,bytes})))};
  if(caseId.startsWith('default-')){
   const f=start('spindle.yaml',original);
   if(warning(f)||!buttonRows(f).some((n:any)=>n.text==='Spindle 0–1')||mapping(f)!==A.id)throw Error('intentional default lost '+JSON.stringify({mapping:mapping(f),buttons:buttonRows(f)}));
   const n=normalized(f);if(caseId==='default-baseline')baseline=n;else if(JSON.stringify(n)!==JSON.stringify(baseline))throw Error('Default frame not identical');
   records.push({width,height,shape,case:caseId,defaultMapping:mapping(f),defaultPrecision:true,frameExact:true,external:0});continue;
  }
  const caller=screen('direct',[{kind:'button',id:'go',text:'Direct indexed',events:{activate:[{kind:'navigate',target:'spindle-indexed.yaml',mode:'push',arguments:{device:'1'}}]}}]);
  let f=caseId==='direct-index'?start('caller.yaml',encode(JSON.stringify(caller))):start('spindles.yaml',list);
  const pick=f.nodes.find(n=>n.kind==='button'&&n.text===(caseId==='direct-index'?'Direct indexed':caseId==='selected-default'?'Fixture A':'Fixture B'));
  if(!pick||!pick.interaction.enabled)throw Error('row unavailable');
  const foc=safe(d.send({kind:'input',event:{kind:'focus',node_id:pick.id,source:'button',repeat:false,timestamp:d.now+1}}));if(foc.some(x=>x.kind==='render'))f=frame(foc);
  if(!f.nodes.some(n=>n.id===pick.id&&n.interaction.focused))throw Error('not focused');
  const r=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}})).find(e=>e.kind==='read_content'&&e.path==='spindle-indexed.yaml');if(!r)throw Error('wrong route');
  if(caseId==='change-before-load')safe(d.send({kind:'machine_snapshot',snapshot:snap([A,C,B])}));
  f=frame(safe(d.send({kind:'content_loaded',key:r.key,path:r.path,bytes:detail})));
  if(caseId==='direct-index'||caseId==='change-before-load'){
   if(!closed(f))throw Error('unconfirmed entry not closed '+JSON.stringify({mapping:mapping(f),buttons:buttonRows(f)}));
  }else{
   if(!selected(f,caseId==='selected-default'?A.id:B.id))throw Error('valid explicitly selected route wrong '+JSON.stringify({mapping:mapping(f),buttons:buttonRows(f)}));
   if(caseId==='selected-default'){records.push({width,height,shape,case:caseId,selectedMapping:mapping(f),defaultOnlyPrecisionHidden:true,external:0});continue;}
   const identity=f.screen_instance_id;
   const update=(s:any)=>{const e=safe(d!.send({kind:'machine_snapshot',snapshot:s}));if(e.some(x=>x.kind==='read_content'))throw Error('auto navigation');return frame(e)};
   if(caseId==='unit-change'){f=update(snap([A,{...B,unit:'normalized'},C]));if(!closed(f))throw Error('unit change not closed');f=update(snap());}
   if(caseId==='session-change'){session=2;f=update(snap());if(!closed(f))throw Error('session change not closed');session=3;f=update(snap());}
   if(['profile-loss','profile-absent','profile-loading','flag-false'].includes(caseId)){
    const status=caseId==='profile-loss'?'error':caseId==='profile-absent'?'absent':caseId==='profile-loading'?'loading':'ready';
    f=update(snap([A,B,C],false,status));if(!closed(f))throw Error('profile loss must close selected route');f=update(snap());}
   if(f.screen_instance_id!==identity||!closed(f))throw Error('lost latch after recovery '+JSON.stringify({mapping:mapping(f),buttons:buttonRows(f),warning:warning(f)}));
  }
  records.push({width,height,shape,case:caseId,closed:true,external:0});
 }catch(e){errors.push({width,height,shape,case:caseId,error:String(e)})}finally{d?.runtime.dispose()}}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Exact split candidate passive negative cases and intentional default exact scene check; no output action. No geometry pixel proof.',before,stable,records,errors},null,2));if(errors.length||records.length!==66||!stable)process.exitCode=1;
