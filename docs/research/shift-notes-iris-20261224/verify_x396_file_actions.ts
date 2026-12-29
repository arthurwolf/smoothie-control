import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const source='examples/interface-sets/universal-small/file-actions.yaml',candidate='docs/research/shift-notes-iris-20261224/X396-file-actions-empty-candidate.yaml',files='examples/interface-sets/universal-small/jobs.yaml',first='/sd/Unknown custom fixture.nc',second='/sd/other.nc';
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)
for(const version of ['before','candidate'])for(const mode of ['direct','listed','removed','session','epoch','active','unavailable']){
let d:Driver|undefined;const manage=version==='before'?source:candidate;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const entry=(path:string)=>({kind:'unknown',selectable:true,path});
const snap={session_id:1,connection_epoch:4,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{'job.move':true,'job.delete':true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'unknown',path:''},job_listing:{entries:[entry(first),entry(second)],complete:true,folder:'/sd'},interface_profile:{status:'ready',cnc:true}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const load=async(q:any,p:string)=>frame(safe(d!.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(p,root)).bytes()})));
let f:any,originalFiles:any=null;
const press=(n:any)=>{const ff=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(ff.focus_id!==n.id)throw Error('Focus mismatch '+n.id);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}));};
if(mode==='direct'){
 const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'file-actions.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('Missing entry request');f=await load(q,manage);
 if(!f.nodes.some(n=>n.id==='file_not_selected.title'&&n.text==='No file selected')||f.nodes.some(n=>['edit_move','edit_delete'].includes(n.id)))throw Error('Direct fallback has mutation controls');
 records.push({width,height,shape,version,mode,reason:'No file selected',external:0});continue;
}
const caller={schema_version:'0.1',id:'x62-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Files',events:{activate:[{kind:'navigate',target:'jobs.yaml',mode:'push',arguments:{file_mode:'manage'}}]}}]}};
const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'x62-entry.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No caller');
f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
const listReq=press(f.nodes.find(n=>n.id==='open')).find(e=>e.kind==='read_content');if(!listReq||!listReq.path.endsWith('jobs.yaml'))throw Error('Wrong actual Files route');
f=await load(listReq,files);originalFiles=f.screen_instance_id;if(!f.nodes.find(n=>n.id==='controller_files')?.list_keys?.includes(first))throw Error('No actual listed fixture');
f=frame(safe(d.send({kind:'input',event:{kind:'select_item',node_id:'controller_files',item_key:first,source:'touch',repeat:false,timestamp:d.now+1}})));
const btn=f.nodes.find(n=>n.id==='file_manage');if(!btn?.interaction.enabled)throw Error('No actual manage affordance');
const action=press(btn).find(e=>e.kind==='read_content');if(!action||action.path!=='file-actions.yaml')throw Error('Wrong manage route');f=await load(action,manage);
if(f.nodes.find(n=>n.id==='edit_source')?.text!==first)throw Error('Captured identity missing');
if(mode!=='listed'){
 const changed:any={...snap,timestamp:1001};
 if(mode==='removed')changed.job_listing={entries:[entry(second)],complete:true,folder:'/sd'};
 if(mode==='unavailable')changed.job_listing=undefined;
 if(mode==='session')changed.session_id=2;
 if(mode==='epoch'){const e=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1001,connection_state:'disconnected'} as any}));if(e.some(e=>e.kind==='read_content'))throw Error('Unexpected disconnected navigation');changed.timestamp=1002;}
 if(mode==='active')changed.job={state:'running',path:second},changed.machine_state='Run';
 const effect=safe(d.send({kind:'machine_snapshot',snapshot:changed}));if(effect.some(e=>e.kind==='read_content'))throw Error('Automatic navigation');f=frame(effect);
}
if(f.nodes.find(n=>n.id==='edit_source')?.text!==first)throw Error('Captured source discarded');
const actions=f.nodes.filter(n=>['edit_move','edit_delete'].includes(n.id));if(actions.length!==2||actions.some(n=>n.interaction.enabled!==(mode==='listed')))throw Error('Incorrect mutation guard '+JSON.stringify(actions.map(n=>[n.id,n.interaction.enabled])));
const reason=f.nodes.find(n=>['Selected file unavailable. Reload Files.','Connection changed. Return to Files and select again.','Machine must be Idle.','Finish or stop the active job before changing files.'].includes(n.text??''))?.text??null;
if(mode==='removed'||mode==='unavailable'){if(reason!=='Selected file unavailable. Reload Files.')throw Error('Wrong unavailable reason '+reason+' nodes '+JSON.stringify(f.nodes.filter(n=>n.text).map(n=>[n.id,n.text])));}
if(mode==='session'||mode==='epoch'){if(reason!=='Connection changed. Return to Files and select again.')throw Error('Wrong context reason '+reason+' nodes '+JSON.stringify(f.nodes.filter(n=>n.text).map(n=>[n.id,n.text])));}
if(mode==='active'){if(reason!=='Machine must be Idle.')throw Error('Wrong active reason '+reason+' nodes '+JSON.stringify(f.nodes.filter(n=>n.text).map(n=>[n.id,n.text])));}
const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!back)throw Error('No Back');
const ret=press(back),rr=ret.find(e=>e.kind==='read_content');if(rr){if(!rr.path.endsWith('jobs.yaml'))throw Error('Wrong Back target');f=await load(rr,files);}else f=frame(ret);
if(f.screen_instance_id!==originalFiles)throw Error('Return not actual Files caller');
records.push({width,height,shape,version,mode,captured:first,reason,mutationEnabled:actions.map(n=>n.interaction.enabled),returnedToActualFiles:true,external:0});
}catch(e){errors.push({width,height,shape,version,mode,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Actual Universal-small current/candidate file-action screen; passive direct entry, real shared Files caller, captured identity and guarded context changes. Only local navigation and Back, no move/delete action or any machine request.',records,errors},null,2));if(errors.length||records.length!==84)process.exitCode=1;
