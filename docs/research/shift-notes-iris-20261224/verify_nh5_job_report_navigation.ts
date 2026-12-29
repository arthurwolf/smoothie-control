import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url);
const base='examples/interface-sets/universal-large/', candidate='docs/research/shift-notes-iris-20261224/NH5-job-report-candidates/';
const names=['job-center.yaml','job-recovery.yaml'];
const files=[...names.flatMap(n=>[base+n,candidate+n]),'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(files.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height] of [[800,480],[320,240],[640,172]])for(const version of ['before','candidate'])for(const state of ['running','paused','unknown']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape:'rect',orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state,path:''},interface_profile:{status:'ready',cnc:true}} as any}));
const start=safe(d.send({kind:'start',interface_id:'universal-large',entry_screen:'job-center.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No center source');
const dir=version==='before'?base:candidate;
const load=async(e:any)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(dir+e.path,root)).bytes()})));
let f=await load(start);
function activate(label:string){const n=f.nodes.find(n=>n.kind==='button'&&n.text===label);if(!n)throw Error('Missing button '+label);const focus=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',timestamp:d!.now+1,repeat:false}})));if(focus.focus_id!==n.id)throw Error('focus mismatch '+n.id);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d!.now+1,repeat:false}}));}
const title=version==='before'?'Job recovery':'Job report', initial=f.screen_instance_id;
const q=activate(title).find(e=>e.kind==='read_content');if(!q||q.path!=='job-recovery.yaml')throw Error('target mismatch');f=await load(q);
const expected=state==='unknown'?'Job state unconfirmed':version==='before'?'Controller reports '+state:'Reported job · '+state[0].toUpperCase()+state.slice(1);
if(!f.nodes.some(n=>n.kind==='text'&&n.text===title)||!f.nodes.some(n=>n.kind==='text'&&n.text===expected))throw Error('title or report mismatch '+JSON.stringify(f.nodes.filter(n=>n.kind==='text').map(n=>n.text)));
const controller=f.nodes.find(n=>n.id==='recovery-controller-state')?.text;
if(version==='candidate'&&width===800&&controller!=='Reported controller state · Idle')throw Error('wide controller state: '+controller);
const effects=activate('Back'),next=effects.find(e=>e.kind==='read_content');if(next){if(next.path!=='job-center.yaml')throw Error('Back mismatch');f=await load(next);}else f=frame(effects);
if(!f.nodes.some(n=>n.kind==='button'&&n.text===title)||initial!==f.screen_instance_id)throw Error('Back failed');
records.push({width,height,version,state,expected,controller,external:0});
}catch(e){errors.push({width,height,version,state,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Synthetic exact native job center → read-only report → local Back; no Refresh, Stop, transport, or physical controller',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==18)process.exitCode=1;
