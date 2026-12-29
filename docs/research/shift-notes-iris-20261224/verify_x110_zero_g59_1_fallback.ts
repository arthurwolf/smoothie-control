import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const source='examples/interface-sets/cnc/zero-g59-1.yaml',candidate='docs/research/shift-notes-iris-20261224/X110-zero-g59-1-fallback-candidate.yaml';
const m={value:1,unit:'mm',validity:'known',observed_at:1000};
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)for(const mode of ['empty','zonly','one','two','xy'])for(const version of ['before','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:mode==='waiting'?0:1000,capabilities:{work_offset:true},axes:mode==='one'?{z:m}:mode==='two'?{x:m,y:m,z:m}:mode==='xy'?{x:m,y:m}:{},configured_axes:{X:'x',Y:'y',Z:'z'},work_offset:{value:7,unit:'',validity:'known',observed_at:1000},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:mode==='waiting'?'unknown':'ready',cnc:true}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const caller={schema_version:'0.1',id:'x159-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open positioning',events:{activate:[{kind:'navigate',target:'zero-g59-1.yaml',mode:'push',arguments:{scope:mode==='zonly'?'z':'all'}}]}}]}};
const start=safe(d.send({kind:'start',interface_id:'cnc',entry_screen:'x159-entry.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No initial source');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
const open=f.nodes.find(n=>n.id==='open');if(!open)throw Error('No entry button');
safe(d.send({kind:'input',event:{kind:'focus',node_id:open.id,source:'button',repeat:false,timestamp:d.now+1}}));const q=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}})).find(e=>e.kind==='read_content');if(!q||q.path!=='zero-g59-1.yaml')throw Error('No passive route');
f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(version==='before'?source:candidate,root)).bytes()})));
const labels=(f:any)=>f.nodes.filter((n:any)=>n.kind==='button'&&(n.text??'').startsWith('Zero G59.1')).map((n:any)=>n.text).sort();
const want=[...(['one','two'].includes(mode)?['Zero G59.1 Z']:[]),...(['two','xy'].includes(mode)?['Zero G59.1 X and Y']:[])].sort();
if(JSON.stringify(labels(f))!==JSON.stringify(want))throw Error('Incorrect axis visibility '+JSON.stringify(labels(f)));
const reason=f.nodes.filter(n=>n.kind==='text'&&['No eligible axes','Z axis unavailable'].includes(n.text??''));
if(reason.length!==(version==='candidate'&&!want.length?1:0))throw Error('Missing/duplicated fallback');
if(reason.length&&reason[0].text!==(mode==='zonly'?'Z axis unavailable':'No eligible axes'))throw Error('Reason mismatch');
const instance=f.screen_instance_id;
const effects=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1001,configured_axes:{X:'x',Y:'y',Z:'z'},axes:{x:m,y:m,z:m},work_offset:{value:7,unit:'',validity:'known',observed_at:1001}} as any}));
if(effects.some(e=>e.kind==='read_content'))throw Error('Auto-navigation on recovery');
const recovered=frame(effects);
if(recovered.screen_instance_id!==instance||JSON.stringify(labels(recovered))!==JSON.stringify(mode==='zonly'?['Zero G59.1 Z']:['Zero G59.1 X and Y','Zero G59.1 Z'])||recovered.nodes.some(n=>n.kind==='text'&&['No eligible axes','Z axis unavailable'].includes(n.text??'')))throw Error('Passive map recovery failed');
records.push({width,height,shape,mode,version,eligible:want,recovered:labels(recovered),external:0});
}catch(e){errors.push({width,height,shape,mode,version,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Passive synthetic chooser entry and profile telemetry changes only; no zero target or machine command activated.',records,errors},null,2));if(errors.length||records.length!==60)process.exitCode=1;
