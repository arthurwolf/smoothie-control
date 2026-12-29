import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),src='examples/interface-sets/laser/laser-preflight.yaml',candidate='docs/research/shift-notes-iris-20261224/NQ2-laser-prepare-candidate.yaml';
const paths=[src,candidate,'examples/shared-screens/machine-v1/motion/work-offset.yaml','examples/interface-sets/laser/laser-setup.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height,shape] of [[800,480,'rect'],[320,240,'rect'],[640,172,'rect'],[240,240,'round']] as const)for(const version of ['before','candidate'])for(const mode of ['ready','unknown','unsupported'])for(const route of ['enclosure','focus','files','origin']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
const m={value:1,unit:'mm',validity:'known',observed_at:1000};
safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{work_offset:mode!=='unsupported'},axes:{x:m,y:m,z:m},configured_axes:{X:'x',Y:'y',Z:'z'},work_offset:{...m,value:1,unit:''},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:mode==='unknown'?'unknown':'ready',laser:true}} as any}));
const start=safe(d.send({kind:'start',interface_id:'laser',entry_screen:'laser-preflight.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No source request');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:await Bun.file(new URL(version==='before'?src:candidate,root)).bytes()})));
const label=route==='enclosure'?version==='before'?'Enclosure status':'Check enclosure':route==='focus'?'Focus':route==='files'?'Choose file':'Work origin';
const n=f.nodes.find(n=>n.kind==='button'&&n.text===label);
if(route==='origin'&&(version==='before'||mode!=='ready')){if(n)throw Error('Origin exposed without capability/profile');records.push({width,height,shape,version,mode,route,hidden:true,external:0});continue;}
if(!n?.interaction.enabled)throw Error('Route missing');
const focused=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',timestamp:d.now+1,repeat:false}})));if(focused.focus_id!==n.id)throw Error('focus mismatch');
const e=safe(d.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d.now+1,repeat:false}})),q=e.find(e=>e.kind==='read_content');const expect=route==='enclosure'?'laser-material.yaml':route==='focus'?'laser-focus.yaml':route==='files'?'shared/machine-v1/jobs/file-browser.yaml':'shared/machine-v1/motion/work-offset.yaml';if(!q||q.path!==expect)throw Error('target mismatch '+q?.path);
if(route==='origin'){f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL('examples/shared-screens/'+q.path.slice(7),root)).bytes()})));if(!f.nodes.length)throw Error('Work offset review absent');}
records.push({width,height,shape,version,mode,route,path:q.path,external:0});
}catch(e){errors.push({width,height,shape,version,mode,route,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Actual existing native runtime, synthetic Laser preparation to exact existing local destinations. Only added origin opens existing chooser; no origin, jog, framing, enclosure actuator, file operation or machine request activated.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==96)process.exitCode=1;
