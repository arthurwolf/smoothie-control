import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),home='examples/interface-sets/printer/home.yaml',prep='examples/interface-sets/printer/print-preflight.yaml',candidate='docs/research/shift-notes-iris-20261224/NS3-print-preflight-v3-candidate.yaml',files=[home,prep,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(files.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height,shape] of [[256,144,'rect'],[320,320,'round'],[640,172,'rect'],[240,240,'round'],[480,480,'rect'],[800,480,'rect'],[1024,600,'rect'],[300,240,'rect'],[480,220,'rect']] as const)for(const profile of ['both','bed','unknown'])for(const version of ['before','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:profile==='unknown'?'unknown':'ready',printer:profile!=='unknown',extruder:profile==='both',heated_bed:profile!=='unknown'}} as any}));
const h=safe(d.send({kind:'start',interface_id:'printer',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!h||h.kind!=='read_content')throw Error('No Home source');
const load=async(e:any,path:string)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(path,root)).bytes()})));
let f=await load(h,home);
function activate(label:string){const n=f.nodes.find(n=>n.kind==='button'&&n.text===label);if(!n)throw Error('Missing button '+label);const focus=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',timestamp:d!.now+1,repeat:false}})));if(focus.focus_id!==n.id)throw Error('focus mismatch '+n.id);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d!.now+1,repeat:false}}));}
const q=activate('Prepare').find(e=>e.kind==='read_content');if(!q||q.path!=='print-preflight.yaml')throw Error('Prepare target mismatch');f=await load(q,version==='before'?prep:candidate);
if(!f.nodes.some(n=>n.kind==='text'&&(version==='before'?['Print preparation','Print prep'].includes(n.text??''):n.text==='Prepare')))throw Error('Arrival title mismatch');
const names=f.nodes.filter(n=>n.kind==='button').map(n=>n.text);
if(names.includes('Filament')!==(profile==='both')||names.includes('Temperatures')!==(profile!=='unknown')||!names.includes('Choose file')||names.includes('Detect machine')!==(profile==='unknown'))throw Error('Device guard mismatch '+names.join(','));
const effects=activate('Back'),next=effects.find(e=>e.kind==='read_content');if(next){if(next.path!=='home.yaml')throw Error('Back route mismatch');f=await load(next,home);}else f=frame(effects);if(!f.nodes.some(n=>n.kind==='button'&&n.text==='Prepare'))throw Error('Back did not restore Home');
records.push({width,height,shape,profile,version,names,returned:true,external:0});
}catch(e){errors.push({width,height,shape,profile,version,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Synthetic Home→Prepare→Back and existing profile gates only; never loaded or activated heating, filament, file, or machine controls',before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
