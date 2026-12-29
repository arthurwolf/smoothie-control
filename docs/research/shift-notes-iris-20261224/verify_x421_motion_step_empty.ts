import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const source='examples/interface-sets/universal-small/motion-step-menu.yaml',candidate='docs/research/shift-notes-iris-20261224/X421-motion-step-empty-candidate.yaml';
const m={value:1,unit:'mm',validity:'known',observed_at:1000};
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)for(const mode of ['waiting','absent','only-y','only-a','mixed-y','legacy','rotary','linear'])for(const version of ['before','candidate'])for(const stepMode of ['fine','coarse']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:mode==='waiting'?0:1000,capabilities:{},axes:mode==='only-y'||mode==='mixed-y'?{y:m}:mode==='only-a'?{a:m}:mode==='rotary'?{b:m}:mode==='linear'?{z:m}:{},configured_axes:mode==='legacy'?null:{X:'x',Z:'z',B:'b',C:'c',Y:'y',A:'a'},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:mode==='waiting'?'unknown':'ready',lathe:true,cnc:mode==='mixed-y'}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const caller={schema_version:'0.1',id:'x421-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open positioning',events:{activate:[{kind:'navigate',target:'motion-step-menu.yaml',mode:'push',arguments:{mode:stepMode}}]}}]}};
const start=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'x421-entry.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No initial source');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
const open=f.nodes.find(n=>n.id==='open');if(!open)throw Error('No entry button');
safe(d.send({kind:'input',event:{kind:'focus',node_id:open.id,source:'button',repeat:false,timestamp:d.now+1}}));const q=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}})).find(e=>e.kind==='read_content');if(!q||q.path!=='motion-step-menu.yaml')throw Error('No passive route');
f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(version==='before'?source:candidate,root)).bytes()})));
if(!f.nodes.some(n=>n.kind==='text'&&((n.text??'').toLowerCase().includes(stepMode))))throw Error('Mode heading missing '+stepMode);
const labels=(f:any)=>f.nodes.filter((n:any)=>n.kind==='button'&&['X','Y','Z','A','B','C'].includes(n.text)).map((n:any)=>n.text).sort();
const want=mode==='linear'?['Z']:mode==='rotary'?['B']:mode==='mixed-y'?['Y']:[];
if(JSON.stringify(labels(f))!==JSON.stringify(want))throw Error('Incorrect axis visibility '+JSON.stringify(labels(f)));
const reason=f.nodes.filter(n=>n.kind==='text'&&['No axes reported','Waiting for status','No eligible axes'].includes(n.text??''));
if(reason.length!==(want.length?0:1))throw Error('Missing/duplicated fallback');
if(reason.length&&reason[0].text!==(version==='candidate'?(mode==='waiting'?'Waiting for status':mode==='only-y'||mode==='only-a'?'No eligible axes':'No axes reported'):'No axes reported'))throw Error('Reason mismatch');
const instance=f.screen_instance_id;
if(want.length){const focused=f.nodes.find(n=>n.kind==='button'&&n.text===want[0]);if(!focused)throw Error('Eligible route absent');safe(d.send({kind:'input',event:{kind:'focus',node_id:focused.id,source:'button',repeat:false,timestamp:d.now+1}}));
 const gone=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,axes:{},timestamp:1001} as any}));if(gone.some(e=>e.kind==='read_content'))throw Error('Auto-navigation on disappearance');const g=frame(gone);if(g.nodes.some(n=>n.id===focused.id&&n.interaction.focused))throw Error('Hidden axis retained focus');if(labels(g).length||!g.nodes.some(n=>n.kind==='text'&&n.text==='No axes reported'))throw Error('Disappearance fallback missing');}

const effects=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1001,configured_axes:{X:'x',Z:'z'},axes:{x:m,z:m}} as any}));
if(effects.some(e=>e.kind==='read_content'))throw Error('Auto-navigation on recovery');
const recovered=frame(effects);
if(recovered.screen_instance_id!==instance||JSON.stringify(labels(recovered))!==JSON.stringify(['X','Z'])||recovered.nodes.some(n=>n.kind==='text'&&['No axes reported','Waiting for status','No eligible axes'].includes(n.text??'')))throw Error('Passive map recovery failed');
records.push({width,height,shape,mode,version,stepMode,eligible:want,recovered:labels(recovered),external:0});
}catch(e){errors.push({width,height,shape,mode,version,stepMode,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Passive synthetic screen entry and map changes only; never activated an axis or sent any machine commands.',records,errors},null,2));if(errors.length||records.length!==192)process.exitCode=1;
