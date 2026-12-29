import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),base='docs/research/shift-notes-iris-20261224/NV3-other-types-candidate.yaml',candidate='docs/research/shift-notes-iris-20261224/NV1-choose-interface-candidate.yaml';
const paths=[base,candidate,'examples/shared-screens/device-v1/responsive/interfaces.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height] of [[800,480],[1024,600],[320,240]])for(const version of ['before','candidate'])for(const mode of ['laser','multi','none','unknown','error']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape:'rect',orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{'query.machine_config':true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:mode==='unknown'?'unknown':mode==='error'?'error':'ready',laser:mode==='laser'||mode==='multi',cnc:mode==='multi',fan:true}} as any}));
const start=safe(d.send({kind:'start',interface_id:'universal-large',entry_screen:'discovery.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No source');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:await Bun.file(new URL(version==='before'?base:candidate,root)).bytes()})));
const n=f.nodes.find(n=>n.kind==='button'&&n.id==='detected-choose-interface');
if(version==='before'||!['laser','multi'].includes(mode)){if(n)throw Error('Shortcut visible with no ready type');records.push({width,height,version,mode,hidden:true,external:0});continue;}
if(!n?.interaction.enabled)throw Error('Missing route');
f=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'keyboard',timestamp:d.now+1,repeat:false}})));if(f.focus_id!==n.id)throw Error('Focus mismatch');
const q=safe(d.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d.now+1,repeat:false}})).find(e=>e.kind==='read_content');if(!q||q.path!=='shared/device-v1/responsive/interfaces.yaml')throw Error('destination '+q?.path);
records.push({width,height,version,mode,path:q.path,external:0});
}catch(e){errors.push({width,height,version,mode,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Exact prior NV3 candidate to added local chooser route; no discovery request or interface selection activated, no settings write, no physical machine.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==30)process.exitCode=1;
