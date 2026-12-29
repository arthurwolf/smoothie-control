import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),records=[],errors=[];
const src='examples/interface-sets/laser/override-adjust.yaml',cand='docs/research/shift-notes-iris-20261224/X129B-supported-bar-layout-candidate.yaml';
for(const target of ['feed','speed'])for(const initial of [0,97,100,200])for(const version of ['before','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width:640,height:172,shape:'rect',orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const id='operator_'+target+'_percent',minus=target==='speed'?'n12':'n10',plus=target==='speed'?'n18':'n16';
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{'override.feed':true,'override.speed':true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},overrides:{[target]:{value:100,unit:'percent',validity:'known',observed_at:1000}},interface_profile:{status:'ready',laser:true}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const caller={schema_version:'0.1',id:'x129b-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open draft',events:{activate:[{kind:'set_state',scope:'session',key:id,value:initial},{kind:'navigate',target:'override-adjust.yaml',mode:'push',arguments:{override:target}}]}}]}};
const start=safe(d.send({kind:'start',interface_id:'laser',entry_screen:'x129b-entry.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No caller source');
let f=frame(safe(d.send({kind:'content_loaded',key:start.key,path:start.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
const press=(nodeId:string)=>{const n=f.nodes.find(n=>n.id===nodeId);if(!n?.interaction.enabled)throw Error('missing enabled '+nodeId);const ff=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(ff.focus_id!==n.id)throw Error('Focus mismatch '+nodeId);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}));};
const q=press('open').find(e=>e.kind==='read_content');if(!q||q.path!=='override-adjust.yaml')throw Error('Wrong route');
const load=async(e:any,p:string)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(p,root)).bytes()})));
f=await load(q,version==='before'?src:cand);
const value=()=>Number(f.nodes.find(n=>n.id===id)?.text);
if(value()!==initial)throw Error('Initial draft lost '+value());
const checkVisual=()=>{if(version==='candidate')for(const n of f.nodes.filter(n=>[id,minus,plus,'n23',target==='speed'?'n27':'n25','range_'+id].includes(n.id))){if(n.bounds.height!==n.clip.height||n.bounds.width!==n.clip.width)throw Error('bar control clipped '+n.id);}};
checkVisual();
const a11y=[f.nodes.find(n=>n.id===minus)?.a11y.label,f.nodes.find(n=>n.id===plus)?.a11y.label];
f=frame(press(minus));const dec=Math.max(0,initial-5);if(value()!==dec)throw Error('Draft decrement '+value());
f=frame(press(plus));const inc=Math.min(200,dec+5);if(value()!==inc)throw Error('Draft increment '+value());checkVisual();
// Presets is a local navigation; Back should restore the existing draft without Apply.
const inst=f.screen_instance_id;const e=press('n23').find(e=>e.kind==='read_content');if(!e||e.path!=='override-presets.yaml')throw Error('No preset route '+e?.path);
f=await load(e,'examples/interface-sets/laser/override-presets.yaml');const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!back)throw Error('No preset Back');
const ret=press(back.id),rr=ret.find(e=>e.kind==='read_content');if(rr){if(rr.path!=='override-adjust.yaml')throw Error('Wrong return');f=await load(rr,version==='before'?src:cand);}else f=frame(ret);
if(f.screen_instance_id!==inst||value()!==inc)throw Error('Draft did not survive local preset return');
records.push({target,initial,version,dec,inc,a11y,presetReturn:true,external:0});
}catch(e){errors.push({target,initial,version,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Native supported 640x172 feed/speed draft values and bounds, local +/- adjustments and preset return. No Apply or machine request.',records,errors},null,2));if(errors.length||records.length!==16)process.exitCode=1;
