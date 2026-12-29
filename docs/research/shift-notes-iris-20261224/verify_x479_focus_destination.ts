import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),records=[],errors=[];
const src='examples/interface-sets/universal/laser-focus.yaml',candidate='docs/research/shift-notes-iris-20261224/X479-universal-laser-focus-candidate.yaml';
const m={value:12,unit:'mm',validity:'known',observed_at:1000};
for(const [width,height,shape] of [[800,480,'rect'],[256,144,'rect']] as const)
for(const mapping of ['unmapped','mapped','unknown'])for(let index=1;index<=9;index++)for(const version of ['current','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const frameName=index<=6?'G'+(53+index):'G59.'+(index-6);
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{work_offset:true,'work_offset.set':true},axes:{x:m,y:m},work_axes:{x:m,y:m},configured_axes:mapping==='unknown'?null:mapping==='mapped'?{X:'x',Y:'y',Z:'z'}:{X:'x',Y:'y'},work_offset:{value:index,unit:'',validity:'known',observed_at:1000},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',laser:true}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const caller={schema_version:'0.1',id:'x479-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Focus setup',events:{activate:[{kind:'navigate',target:'laser-focus.yaml',mode:'push'}]}}]}};
const q=safe(d.send({kind:'start',interface_id:'universal',entry_screen:'x479-entry.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No caller');
let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
const press=(n:any)=>{const ff=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(ff.focus_id!==n.id)throw Error('Focus mismatch '+n.id);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}));};
const req=press(f.nodes.find(n=>n.id==='open')).find(e=>e.kind==='read_content');if(!req||req.path!=='laser-focus.yaml')throw Error('Wrong local focus route');
const load=async(e:any,p:string)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(p,root)).bytes()})));
f=await load(req,version==='current'?src:candidate);const instance=f.screen_instance_id;
const label='Set '+frameName+' Z origin…';const confirm=f.nodes.find(n=>n.kind==='button'&&n.text===label);if(!confirm?.interaction.enabled||f.nodes.some(n=>n.kind==='button'&&n.text==='Jog focus Z'))throw Error('Target link/jog mismatch');
if(version==='candidate'){
 const expected=mapping==='unmapped'?'Z axis not configured':mapping==='mapped'?'Waiting for Z status':'No Z status';
 const n=f.nodes.find(n=>n.id==='focus_z_unavailable');if(n?.text!==expected)throw Error('Wrong local missing-Z reason '+n?.text);
}
const dest=index===1?'shared/machine-v1/common/zero-confirm.yaml':index<=6?'shared/machine-v1/motion/zero-work-origin.yaml':'zero-g59-'+(index-6)+'.yaml';
const e=press(confirm).find(e=>e.kind==='read_content');if(!e||e.path!==dest)throw Error('Wrong actual confirmation route '+e?.path);
const path=dest.startsWith('shared/')?'examples/shared-screens/'+dest.slice(7):'examples/interface-sets/universal/'+dest;
f=await load(e,path);
const mutation=f.nodes.filter(n=>n.kind==='button'&&/^Zero G/.test(n.text??''));
if(mutation.some(n=>n.interaction.enabled))throw Error('Invalid Z confirmation exposes enabled mutation '+JSON.stringify(mutation.map(n=>n.text)));
const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!back)throw Error('No Back from confirmation');
const ret=press(back),rr=ret.find(e=>e.kind==='read_content');if(rr){if(rr.path!=='laser-focus.yaml')throw Error('Wrong return');f=await load(rr,version==='current'?src:candidate);}else f=frame(ret);
if(f.screen_instance_id!==instance||!f.nodes.some(n=>n.kind==='button'&&n.text===label))throw Error('Wrong restored context');
const recovery=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1001,configured_axes:{X:'x',Y:'y',Z:'z'},axes:{x:m,y:m,z:m}} as any}));
if(recovery.some(e=>e.kind==='read_content'))throw Error('Automatic navigation after Z mapping');f=frame(recovery);
if(!f.nodes.some(n=>n.kind==='button'&&n.text==='Jog focus Z')||f.nodes.some(n=>n.id==='focus_z_unavailable'))throw Error('Passive Z recovery incorrect');
records.push({width,height,shape,mapping,index,version,frameName,dest,mutationEnabled:0,returned:true,passiveRecovery:true,external:0});
}catch(e){errors.push({width,height,shape,mapping,index,version,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Actual Universal focus to nine existing origin confirmation destinations with missing Z, known target link preserved, no enabled invalid-axis mutation, actual Back and passive recovery; no zero/jog/laser command invoked.',records,errors},null,2));if(errors.length||records.length!==108)process.exitCode=1;
