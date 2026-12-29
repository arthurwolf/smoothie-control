import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const source='examples/interface-sets/universal-small/motion-step-menu.yaml',candidate='docs/research/shift-notes-iris-20261224/X421U-motion-step-unit-candidate.yaml';
const hashes=async()=>Object.fromEntries(await Promise.all([source,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'].map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes();
const m={value:1,unit:'mm',validity:'known',observed_at:1000},r={...m,unit:'degree'},u={...m,unit:'unknown'},st={...m,validity:'stale'};
const modes=[['linear',{x:m,z:m},null,['X','Z'],true],['mixed',{x:m,a:r},null,['X','A'],true],['rotary',{b:r,c:r},null,['B','C'],false],['unknown',{a:u},null,['A'],false],['stale',{x:st,b:r},null,['X','B'],false],['lathe-hidden',{y:m,b:r},{Y:'y',B:'b'},['B'],false],['mapped',{rail:m,rot:r},{X:'rail',C:'rot'},['X','C'],true],['absent',{},null,[],false]] as const;
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[300,300,'rect'],[240,240,'round'],[360,360,'round']] as const)for(const [mode,axes,configured_axes,want,linear] of modes)for(const stepMode of ['fine','coarse']){
let controls:any;
for(const version of ['before','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes,configured_axes,outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',lathe:mode==='lathe-hidden',cnc:mode!=='lathe-hidden'}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const caller={schema_version:'0.1',id:'x421-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open positioning',events:{activate:[{kind:'navigate',target:'motion-step-menu.yaml',mode:'push',arguments:{mode:stepMode}}]}}]}};
const start=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'x421-entry.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No initial source');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
const open=f.nodes.find(n=>n.id==='open');if(!open)throw Error('No entry button');
safe(d.send({kind:'input',event:{kind:'focus',node_id:open.id,source:'button',repeat:false,timestamp:d.now+1}}));const q=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}})).find(e=>e.kind==='read_content');if(!q||q.path!=='motion-step-menu.yaml')throw Error('No passive route');
f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(version==='before'?source:candidate,root)).bytes()})));

const bs=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text?.replace(' °',''),enabled:n.interaction.enabled}));
if(version==='before')controls=bs;else if(JSON.stringify(bs)!==JSON.stringify(controls))throw Error('Existing action identity or guard changed');
const selected=f.nodes.filter(n=>n.kind==='button'&&/^[XYZABC]( °)?$/.test(n.text??''));
if(JSON.stringify(selected.map(n=>n.text?.replace(' °','')).sort())!==JSON.stringify([...want].sort()))throw Error('Axis visibility mismatch '+JSON.stringify(selected.map(n=>n.text)));
for(const q of selected){const c=q.text?.[0]??'',key=(configured_axes as any)?.[c]??c.toLowerCase(),reading=(axes as any)[key],expected=version==='candidate'&&['A','B','C'].includes(c)&&reading?.unit==='degree'&&reading?.validity==='known'?c+' °':c;if(q.text!==expected)throw Error('Axis unit label '+q.text+' != '+expected);}
const texts=f.nodes.filter(n=>typeof n.text==='string').map(n=>n.text);
const mm=stepMode==='fine'?'0.01 mm':'1 mm';const hasMM=texts.some(t=>t.includes(mm));
if(hasMM!==(version==='before'||linear))throw Error('Linear summary mismatch '+JSON.stringify({texts,linear}));
if(version==='candidate'&&linear&&!texts.some(t=>t.includes(mm)&&t.toLowerCase().includes('linear')))throw Error('Explicit linear scope missing '+JSON.stringify(texts));
if(version==='candidate'&&!linear&&!texts.some(t=>t.includes('Axis units')))throw Error('No non-linear mode summary '+JSON.stringify(texts));
records.push({width,height,shape,mode,version,stepMode,eligible:selected.map(n=>n.text),texts,external:0});
}catch(e){errors.push({width,height,shape,mode,version,stepMode,error:String(e)})}finally{d?.runtime.dispose()}}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Passive synthetic navigation only to positioning-menu; no axis activation, no machine commands or physical motion.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==224)process.exitCode=1;
