import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),src='examples/interface-sets/universal-small/heater-presets.yaml',candidate='docs/research/shift-notes-iris-20261224/X398-heater-presets-fallback-candidate.yaml';
const paths=[src,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height,shape] of [[800,480,'rect'],[320,240,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)for(const version of ['before','candidate'])for(const mode of ['loading','error','ready']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:mode,laser:mode==='ready'}} as any}));
const caller={schema_version:'0.1',id:'x398-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open fallback',events:{activate:[{kind:'navigate',target:'heater-presets.yaml',mode:'push',arguments:{heater:'hotend'}}]}}]}};
const start=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'x398-entry.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No caller source');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
function activate(n:any){const ff=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(ff.focus_id!==n.id)throw Error('Focus mismatch');return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}));}
const open=f.nodes.find(n=>n.id==='open');if(!open)throw Error('No open');
const q=activate(open).find(e=>e.kind==='read_content');if(!q||q.path!=='heater-presets.yaml')throw Error('No heater preset route');
f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(version==='before'?src:candidate,root)).bytes()})));
const reason=f.nodes.find(n=>['unavailable-reason','unavailable_tools.title','unavailable_config.title'].includes(n.id));
if(!reason?.text||version==='candidate'&&mode==='ready'&&reason.text!=='Heater unavailable')throw Error('Fallback reason missing or wrong');
const targets=f.nodes.filter(n=>n.kind==='button'&&['Available tools','Tools','Machine configuration','Controller','Controller configuration'].includes(n.text??''));
if(targets.length!==1||!(mode==='error'?['Machine configuration','Controller','Controller configuration']:['Available tools','Tools']).includes(targets[0].text??''))throw Error('Fallback action gate');
const target=mode==='error'?'discovery.yaml':'extensions.yaml';
const e=activate(targets[0]).find(e=>e.kind==='read_content');if(!e||e.path!==target)throw Error('destination '+e?.path);
const requestedPath=e.path;const dest=target.startsWith('shared/')?'examples/shared-screens/'+target.slice(7):'examples/interface-sets/universal-small/'+target;
const old=f.screen_instance_id;f=frame(safe(d.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(dest,root)).bytes()})));
const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!back)throw Error('No local destination Back');
const ret=activate(back),rr=ret.find(e=>e.kind==='read_content');if(rr){if(rr.path!=='heater-presets.yaml')throw Error('Wrong return');f=frame(safe(d.send({kind:'content_loaded',key:rr.key,path:rr.path,bytes:await Bun.file(new URL(version==='before'?src:candidate,root)).bytes()})));}else f=frame(ret);
if(f.screen_instance_id!==old)throw Error('Wrong restored screen');
const update=safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1001,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',laser:true}} as any}));if(update.some(e=>e.kind==='read_content'))throw Error('Passive profile change navigated');f=frame(update);
if(!f.nodes.some(n=>['unavailable-reason','unavailable_tools.title'].includes(n.id)))throw Error('Unsupported fallback lost on ready');
records.push({width,height,shape,version,mode,reason:reason.text,button:targets[0].text,path:requestedPath,returned:true,external:0});
}catch(e){errors.push({width,height,shape,version,mode,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Native unsupported Universal-small heater preset profile fallback, explicit local route only for reason. No heater action, transport or machine request.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==36)process.exitCode=1;
