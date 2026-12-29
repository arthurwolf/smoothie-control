import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),src='examples/interface-sets/universal-small/move-axis.yaml',candidate='docs/research/shift-notes-iris-20261224/X423-move-axis-fallback-candidate.yaml',status='examples/interface-sets/universal-small/status.yaml';
const paths=[src,candidate,status,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)for(const version of ['before','candidate'])for(const mode of ['waiting','absent','missing-config','present-empty','recover']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected external or diagnostic effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const snapshot={session_id:1,connection_state:'connected',machine_state:mode==='waiting'?'Unknown':'Idle',timestamp:mode==='waiting'?0:1000,capabilities:{},axes:mode==='present-empty'?{z:{value:0,unit:'mm',validity:'unknown',observed_at:0}}:{},work_axes:{},machine_axes:{},configured_axes:mode==='missing-config'?undefined:{X:'x',Z:'z'},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:mode==='waiting'?'unknown':'ready',lathe:true}};safe(d.send({kind:'machine_snapshot',snapshot:snapshot as any}));
const caller={schema_version:'0.1',id:'x423-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open observations',events:{activate:[{kind:'navigate',target:'move-axis.yaml',mode:'push',arguments:{axis:'z'}}]}}]}};
const start=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'x423-entry.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No source');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
function activate(n:any){const ff=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(ff.focus_id!==n.id)throw Error('Focus mismatch');return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}));}
const q=activate(f.nodes.find(n=>n.id==='open')).find(e=>e.kind==='read_content');if(!q||q.path!=='move-axis.yaml')throw Error('No observation route');
const load=async(e:any,p:string)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(p,root)).bytes()})));
f=await load(q,version==='before'?src:candidate);const reason=f.nodes.find(n=>(n.id==='unavailable-reason'||n.id==='unavailable-reason.title')&&n.kind==='text');
if(mode==='present-empty'){if(reason)throw Error('Resolved axis incorrectly fallback');records.push({width,height,shape,version,mode,resolved:true,external:0});continue;}
const expected=mode==='waiting'?'Waiting for status':'Axis not available';if(reason?.text!==expected)throw Error('Fallback reason '+reason?.text);
if(mode==='recover'){const effects=safe(d.send({kind:'machine_snapshot',snapshot:{...snapshot,timestamp:1001,axes:{z:{value:0,unit:'mm',validity:'known',observed_at:1001}}} as any}));if(effects.some(e=>e.kind==='read_content'))throw Error('Passive recovery auto navigation');const updated=frame(effects);if(updated.nodes.some(n=>n.id==='unavailable-reason'||n.id==='unavailable-reason.title'))throw Error('Passive recovery retained fallback');records.push({width,height,shape,version,mode,recovered:true,external:0});continue;}
const n=f.nodes.find(n=>n.kind==='button'&&n.text==='Machine status');if(!n?.interaction.enabled)throw Error('Missing status action');
const oldInstance=f.screen_instance_id, e=activate(n).find(e=>e.kind==='read_content');if(!e||e.path!=='status.yaml')throw Error('status route missing');f=await load(e,status);
const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!back)throw Error('Missing status Back');
const effects=activate(back),br=effects.find(e=>e.kind==='read_content');if(br){if(br.path!=='move-axis.yaml')throw Error('Back route');f=await load(br,version==='before'?src:candidate);}else f=frame(effects);
if(f.screen_instance_id!==oldInstance||!f.nodes.some(n=>(n.id==='unavailable-reason'||n.id==='unavailable-reason.title')))throw Error('Back did not restore fallback');
records.push({width,height,shape,version,mode,reason:expected,status:'status.yaml',returned:true,external:0});
}catch(e){errors.push({width,height,shape,version,mode,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Native exact Lathe observe-axis Z fallback, resolved unknown frame and local status return only; query.status capability absent; no physical transport or motion action.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==60)process.exitCode=1;
