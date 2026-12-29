import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),src='examples/interface-sets/prusa/control.yaml',candidate='docs/research/shift-notes-iris-20261224/NX2-prusa-control-candidate.yaml';
const paths=[src,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[320,240,'rect'],[640,172,'rect'],[240,240,'round'],[256,144,'rect']] as const)for(const version of ['before','candidate'])for(const mode of ['full','none','temp','fan'])for(const [route,target] of [['Move axis','shared/machine-v1/common/motion-alt.yaml'],['Temperature','shared/machine-v1/common/temperature-alt.yaml'],['Fan','shared/machine-v1/outputs/fan.yaml'],['Calibration and tests','shared/machine-v1/common/leveling.yaml']]){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',printer:true,extruder:mode==='temp'||mode==='full',heated_bed:mode==='temp'||mode==='full',fan:mode==='fan'||mode==='full'}} as any}));
const start=safe(d.send({kind:'start',interface_id:'prusa',entry_screen:'control.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('Missing source request');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:await Bun.file(new URL(version==='before'?src:candidate,root)).bytes()})));
const n=f.nodes.find(n=>n.kind==='button'&&(n.text===route||n.a11y.label===route));
if((route==='Temperature'&&!['temp','full'].includes(mode))||(route==='Fan'&&!['fan','full'].includes(mode))){if(n)throw Error('Unsupported option visible');records.push({width,height,shape,version,mode,route,hidden:true,external:0});continue;}
if(!n?.interaction.enabled)throw Error('Route missing');
const fo=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d.now+1}})));if(fo.focus_id!==n.id)throw Error('Focus mismatch');
const q=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}})).find(e=>e.kind==='read_content');if(!q||q.path!==target)throw Error('target '+q?.path);
records.push({width,height,shape,version,mode,route,path:q.path,external:0});
}catch(e){errors.push({width,height,shape,version,mode,route,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Native Prusa Control local navigation and temperature/fan capability visibility with synthetic snapshots. Destination requested but no machine effect or physical action.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==192)process.exitCode=1;
