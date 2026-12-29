import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const source='examples/interface-sets/universal/run-printer.yaml',candidate='docs/research/shift-notes-iris-20261224/X502-run-printer-idle-candidate.yaml';
const files='examples/shared-screens/machine-v1/jobs/controller-files.yaml',review='examples/interface-sets/universal/job-review.yaml',program='/sd/synthetic.nc';
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)for(const mode of ['idle','unknown-idle','unknown-run','waiting','selected','complete','stale-complete'])for(const version of ['before','candidate']){
 let d:Driver|undefined;try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const snap={session_id:1,connection_epoch:1,connection_state:'connected',machine_state:mode==='unknown-run'?'Run':mode==='waiting'?'unknown':'Idle',timestamp:['waiting','stale-complete'].includes(mode)?0:1000,capabilities:{'job.select':true,'job.start':true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:mode==='selected'?'selected':mode.includes('complete')?'complete':mode==='idle'?'idle':'unknown',path:mode==='selected'||mode.includes('complete')?program:''},job_listing:{entries:[{kind:'unknown',selectable:true,path:program}],complete:true,folder:'/sd'},interface_profile:{status:'ready',printer:true}};
 safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
 const load=async(q:any,p:string)=>frame(safe(d!.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(p,root)).bytes()})));
 const caller={schema_version:'0.1',id:'x502-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open monitor',events:{activate:[{kind:'navigate',target:'run-printer.yaml',mode:'push'}]}}]}};
 const q=safe(d.send({kind:'start',interface_id:'universal',entry_screen:'x502-entry.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No entry');
 let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
 const press=(node:any)=>{if(!node?.interaction.enabled)throw Error('No enabled local link');const g=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:node.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(g.focus_id!==node.id)throw Error('Focus mismatch '+node.id);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}))};
 const open=press(f.nodes.find(n=>n.id==='open')).find(e=>e.kind==='read_content');if(!open||open.path!=='run-printer.yaml')throw Error('No monitor route');
 f=await load(open,version==='before'?source:candidate);const monitor=f.screen_instance_id;
 const nojob=f.nodes.filter(n=>n.kind==='text'&&n.text==='No job running');if(nojob.length!==(mode==='idle'?1:0))throw Error('False or absent idle assertion');
 const choose=f.nodes.filter(n=>n.kind==='button'&&n.text==='Choose file');if(choose.length!==(['idle','unknown-idle'].includes(mode)?1:0))throw Error('Choose file count '+choose.length);
 let localRoute=null,returned=false,syntheticRefresh=0;
 if(['unknown-run','waiting','stale-complete'].includes(mode)){
  const refresh=f.nodes.find(n=>n.kind==='button'&&n.text==='Refresh');if(!refresh?.interaction.enabled)throw Error('Missing Refresh');
  safe(d.send({kind:'input',event:{kind:'focus',node_id:refresh.id,source:'button',repeat:false,timestamp:d.now+1}}));
  const effects=d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}});
  const requests=effects.filter(e=>e.kind==='machine_request');if(requests.length!==1||requests[0].intent.kind!=='refresh_status')throw Error('Unexpected synthetic refresh shape');
  safe(effects.filter(e=>e.kind!=='machine_request'));syntheticRefresh=1;
  const pending=frame(effects);if(pending.nodes.find(n=>n.id===refresh.id)?.interaction.enabled)throw Error('Refresh not disabled pending');
  const repeated=d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}});safe(repeated);
  const settledRaw=d.send({kind:'machine_completed',key:requests[0].key,delivery_state:'not_sent',result:{ok:false,error:{code:'permission_denied',message:'Synthetic refusal; no transport',retryable:false}}});const expected=settledRaw.filter(e=>e.kind==='diagnostic'&&e.error?.code==='permission_denied'&&e.error?.message==='Synthetic refusal; no transport');if(expected.length!==1)throw Error('Expected synthetic refusal diagnostic missing');const settled=safe(settledRaw.filter(e=>!expected.includes(e)));
  f=frame(settled);if(!f.nodes.find(n=>n.id===refresh.id)?.interaction.enabled)throw Error('Refresh not reenabled at refusal');if(!f.nodes.some(n=>n.text==='Refresh not sent'||n.text==='Not sent'))throw Error('Refresh refusal feedback absent');
 }
 if(['idle','unknown-idle'].includes(mode)){
  const req=press(choose[0]).find(e=>e.kind==='read_content');if(!req?.path.endsWith('controller-files.yaml'))throw Error('Choose file route changed');
  f=await load(req,files);if(!f.nodes.find(n=>n.id==='controller_files')?.list_keys?.includes(program))throw Error('Missing synthetic list');
  f=frame(safe(d.send({kind:'input',event:{kind:'select_item',node_id:'controller_files',item_key:program,source:'touch',repeat:false,timestamp:d.now+1}})));
  const select=f.nodes.find(n=>n.id==='file_choose');if(!select?.interaction.enabled)throw Error('File choice missing'); // Never activate: it requests job_select.
  localRoute=req.path;
 }else if(mode==='selected'){
  const link=f.nodes.find(n=>n.kind==='button'&&n.text==='Review before start');const req=press(link).find(e=>e.kind==='read_content');if(req?.path!=='job-review.yaml')throw Error('Selected Review route changed');f=await load(req,review);localRoute=req.path;
 }
 if(localRoute){const ret=press(f.nodes.find(n=>n.kind==='button'&&n.text==='Back'));const rr=ret.find(e=>e.kind==='read_content');if(rr){if(rr.path!=='run-printer.yaml')throw Error('Wrong return');f=await load(rr,version==='before'?source:candidate)}else f=frame(ret);if(f.screen_instance_id!==monitor)throw Error('Back did not return to monitor');returned=true}
 records.push({width,height,shape,mode,version,localRoute,returned,syntheticRefresh,external:0});
 }catch(e){errors.push({width,height,shape,mode,version,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:'Passive synthetic monitor, actual Files and Review local routes only. Never activate file select, start, heater, cancel, pause or motion. Mock read-only refresh effects captured without any transport.',records,errors},null,2));if(errors.length||records.length!==84)process.exitCode=1;
