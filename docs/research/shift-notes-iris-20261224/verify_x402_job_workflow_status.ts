import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url);
const src='examples/interface-sets/universal-small/job-center.yaml', candidate='docs/research/shift-notes-iris-20261224/X402-job-workflow-status-candidate.yaml';
const paths=[src,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
const modes=['no-response','disconnected','unknown','idle','selected','selected-no-path','starting','running','pause_requested','paused','resume_requested','suspended','cancelling','complete','failed','unexpected'];
const full:Record<string,string>={'no-response':'Job status unavailable','disconnected':'Job status unavailable','unknown':'Job status unavailable','idle':'Last reported · Idle','selected':'Last reported · File selected','selected-no-path':'Selection unconfirmed','starting':'Start requested','running':'Last reported · Running','pause_requested':'Pause requested','paused':'Last reported · Paused','resume_requested':'Resume requested','suspended':'Last reported · Suspended','cancelling':'Cancel requested','complete':'Last reported · File complete','failed':'Last reported · Failed','unexpected':'Job status unavailable'};
const short:Record<string,string>={'no-response':'Job · No status','disconnected':'Job · No status','unknown':'Job · No status','idle':'Job · Last: idle','selected':'Job · Last: selected','selected-no-path':'Job · File unconfirmed','starting':'Job · Start request','running':'Job · Last: running','pause_requested':'Job · Pause request','paused':'Job · Last: paused','resume_requested':'Job · Resume req.','suspended':'Job · Last: suspended','cancelling':'Job · Cancel req.','complete':'Job · Last: file done','failed':'Job · Last: failed','unexpected':'Job · No status'};
const state=(mode:string)=>({session_id:1,connection_state:mode==='disconnected'?'disconnected':'connected',machine_state:mode==='running'?'Run':'Idle',timestamp:mode==='no-response'?0:1000,status_observed_at:mode==='no-response'?undefined:999,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:['no-response','disconnected'].includes(mode)?'idle':mode==='selected-no-path'?'selected':mode==='unexpected'?'made_up':mode,path:mode==='selected'?'/sd/fixture.nc':undefined}});
for(const [width,height,shape,long] of [[800,480,'rect',true],[360,360,'round',true],[300,300,'rect',false],[256,144,'rect',false],[240,240,'round',false],[480,220,'rect',false],[640,172,'rect',true]] as const)
for(const mode of modes){
 let controls:any;
 for(const ver of ['before','candidate']){
  let d:Driver|undefined;
  try{
   d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
   const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
   safe(d.send({kind:'machine_snapshot',snapshot:state(mode) as any}));
   const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'job-center.yaml'})).find(e=>e.kind==='read_content');
   if(!q)throw Error('No source');
   const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(ver==='before'?src:candidate,root)).bytes()})));
   const bs=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label,enabled:n.interaction.enabled}));
   const labels=bs.map(n=>n.label??n.text);
   const review=labels.some(t=>t==='Review job'),cancel=labels.some(t=>t==='Review cancellation');
   if(review!==(mode==='selected')||cancel!==['running','paused','suspended','pause_requested'].includes(mode))throw Error('Existing action guard mismatch '+JSON.stringify({mode,review,cancel,labels}));
   if(ver==='before')controls=bs;else if(JSON.stringify(bs)!==JSON.stringify(controls))throw Error('Action identities/guards changed');
   const expected=long?full[mode]:short[mode];
   const text=f.nodes.filter(n=>typeof n.text==='string').map(n=>n.text);
   const status=f.nodes.find(n=>n.text===expected);
   if(ver==='before'&&status)throw Error('Baseline unexpectedly already contains state label');
   if(ver==='candidate'&&!status)throw Error('Expected status missing '+JSON.stringify({expected,text}));
   records.push({width,height,shape,mode,ver,status:status?.text??null,geometry:status?{bounds:status.bounds,clip:status.clip}:null,buttons:bs,external:0});
  }catch(e){errors.push({width,height,shape,mode,ver,error:String(e)});}finally{d?.runtime.dispose();}
 }
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Actual isolated portable native job-workflow passive source replay: no operations or device, original selected/path and cancellation guards checked independently, candidate labels and geometry.',before,stable,records,errors},null,2));
if(!stable||errors.length||records.length!==224)process.exitCode=1;
