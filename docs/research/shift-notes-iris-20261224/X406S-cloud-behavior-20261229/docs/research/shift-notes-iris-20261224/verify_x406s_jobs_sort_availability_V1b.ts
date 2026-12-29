import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const source='docs/research/shift-notes-iris-20261224/X406S-jobs-sort-availability-baseline.yaml',candidate='docs/research/shift-notes-iris-20261224/X406S-jobs-sort-availability-candidate.yaml';
const hashes=async()=>Object.fromEntries(await Promise.all([source,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'].map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes();

const entries=[{kind:'unknown',selectable:true,path:'/sd/z-fixture.nc'},{kind:'unknown',selectable:true,path:'/sd/a-fixture.nc'}];
const scenarios=[['neither',false,false,[],true,'connected'],['select-only',false,true,[],true,'connected'],['list-empty',true,false,[],true,'connected'],['list-populated',true,false,entries,true,'connected'],['both-populated',true,true,entries,true,'connected'],['partial-populated',true,true,entries,false,'connected'],['cached-disconnected',true,true,entries,false,'disconnected']] as const;
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)
for(const [scenario,list,select,es,complete,connection_state] of scenarios)
for(const version of ['before','candidate']){
let d:Driver|undefined;try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 const safe=(effects:any[])=>{if(effects.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(effects.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return effects};
 const snap={session_id:1,connection_epoch:1,connection_state,machine_state:'Idle',timestamp:1000,capabilities:{'job.list':list,'job.select':select},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},job_listing:{entries:es,complete,folder:'/sd'},interface_profile:{status:'ready',cnc:true}};
 safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
 const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'jobs.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(version==='before'?source:candidate,root)).bytes()})));
 const instance=f.screen_instance_id,sort=f.nodes.find(n=>n.id==='file_sort'),find=f.nodes.find(n=>n.id==='file_find'),refresh=f.nodes.find(n=>n.kind==='button'&&n.a11y?.label==='Refresh files');
 const expected=version==='before'||(list&&es.length>0),first=sort?.text;
 if(!sort||sort.interaction.enabled!==expected||first!=='Sort')throw Error(JSON.stringify({scenario,version,expected,sort}));
 if(Boolean(find)!==(list||select))throw Error('Find eligibility changed');
 if(!refresh||refresh.interaction.enabled!==list)throw Error('Refresh eligibility changed '+JSON.stringify(refresh));
 const e=safe(d.send({kind:'input',event:{kind:'focus',node_id:sort.id,source:'button',repeat:false,timestamp:d.now+1}}));
 if(e.some(x=>x.kind==='render'))f=frame(e);
 const focused=f.nodes.find(n=>n.id===sort.id)?.interaction.focused===true;
 const labels=[first];
 if(expected){
  if(!focused)throw Error('Eligible Sort failed focus');
  for(let i=0;i<4;i++){
   const q=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}}));if(q.some(x=>x.kind==='read_content'))throw Error('Sort navigated');
   if(!q.some(x=>x.kind==='render'))throw Error('Sort did not render');f=frame(q);
   if(f.screen_instance_id!==instance)throw Error('Sort changed screen');
   const n=f.nodes.find(n=>n.id===sort.id);if(!n)throw Error('Sort disappeared');labels.push(n.text);
  }
  if(JSON.stringify(labels)!==JSON.stringify(['Sort','Name','Size','Recent','Sort']))throw Error('Sort cycle mismatch '+JSON.stringify(labels));
 }else{
  if(focused){const q=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}}));if(q.some(x=>x.kind==='render'))f=frame(q);if(q.some(x=>x.kind==='read_content'))throw Error('Disabled Sort navigated');}
  if(f.nodes.find(n=>n.id===sort.id)?.text!=='Sort')throw Error('Disabled Sort mutated local order');
 }
 // Dynamic capability/list recovery and loss must never cause automatic route or command.
 const update=(snapshot:any)=>{const q=safe(d.send({kind:'machine_snapshot',snapshot}));if(q.some(x=>x.kind==='read_content'))throw Error('Unexpected navigation');return frame(q)};
 const recovered=update({...snap,connection_state:'connected',capabilities:{'job.list':true,'job.select':true},job_listing:{entries,complete:true,folder:'/sd'},timestamp:1001});
 if(!recovered.nodes.find(n=>n.id==='file_sort')?.interaction.enabled||recovered.screen_instance_id!==instance)throw Error('Recovery failed');
 const lost=update({...snap,connection_state:'connected',capabilities:{'job.list':true,'job.select':true},job_listing:{entries:[],complete:true,folder:'/sd'},timestamp:1002});
 if(lost.nodes.find(n=>n.id==='file_sort')?.interaction.enabled!==(version==='before')||lost.screen_instance_id!==instance)throw Error('Loss mismatch');
 records.push({width,height,shape,scenario,version,sortInitiallyEnabled:expected,focused,labels,findPresent:Boolean(find),refreshEnabled:refresh.interaction.enabled,recovery:true,loss:true,external:0});
}catch(e){errors.push({width,height,shape,scenario,version,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Native isolated file utility behavior, keyboard Sort focus/activation only; no actual controller effect, file or machine operation.',before,stable,records,errors},null,2));if(errors.length||records.length!==84||!stable)process.exitCode=1;
