import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url);
const src='examples/interface-sets/laser/laser-focus.yaml',candidate='docs/research/shift-notes-iris-20261224/NQ1-laser-focus-candidate.yaml';
const dest54='shared/machine-v1/common/zero-confirm.yaml',dest55='shared/machine-v1/motion/zero-work-origin.yaml';
const paths=[src,candidate,...[1,2,3].map(i=>'examples/interface-sets/laser/zero-g59-'+i+'.yaml'),'examples/shared-screens/'+dest54.slice(7),'examples/shared-screens/'+dest55.slice(7),'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
const m={value:12,unit:'mm',validity:'known',observed_at:1000};
for(const [width,height,shape] of [[800,480,'rect'],[320,240,'rect'],[640,172,'rect'],[240,240,'round']] as const)for(const version of ['before','candidate'])for(const offset of [1,2,3,4,5,6,7,8,9]){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{work_offset:true,'work_offset.set':true},axes:{x:m,y:m,z:m},work_axes:{x:m,y:m,z:m},machine_axes:{x:m,y:m,z:m},configured_axes:{X:'x',Y:'y',Z:'z'},work_offset:{...m,value:offset,unit:''},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',laser:true,probe:true}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const start=safe(d.send({kind:'start',interface_id:'laser',entry_screen:'laser-focus.yaml'})).find(e=>e.kind==='read_content');if(!start)throw Error('No source');
const load=async(e:any,path:string)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(path,root)).bytes()})));
let f=await load(start,version==='before'?src:candidate);
const code=offset<=6?'G'+(53+offset):'G59.'+(offset-6), label=version==='before'?'Set '+code+' Z origin…':'Set focus height as zero…';
const shortcuts=f.nodes.filter(n=>n.kind==='button'&&n.text===label);
if(shortcuts.length!==1||!shortcuts[0].interaction.enabled)throw Error('Shortcut wrong');
const n=shortcuts[0];if(version==='candidate'&&n.a11y.label!=='Set focus height as zero ('+code+')')throw Error('a11y fixture mismatch');
const focus=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',timestamp:d.now+1,repeat:false}})));if(focus.focus_id!==n.id)throw Error('Focus mismatch');
const q=safe(d.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d.now+1,repeat:false}})).find(e=>e.kind==='read_content');if(!q||q.path!==(offset===1?dest54:offset<=6?dest55:'zero-g59-'+(offset-6)+'.yaml'))throw Error('destination mismatch');
f=await load(q,q.path.startsWith('shared/')?'examples/shared-screens/'+q.path.slice(7):'examples/interface-sets/laser/'+q.path);
const zero=f.nodes.filter(n=>n.kind==='button'&&n.interaction.enabled&&/^Zero /.test(n.text??''));
if(zero.length!==1||zero[0].text!=='Zero '+code+' Z')throw Error('Review scope wrong '+JSON.stringify(zero.map(n=>n.text)));
const next=offset===9?1:offset+1;
f=frame(safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:d.now+1,work_offset:{...snap.work_offset,value:next,observed_at:d.now+1}} as any})));
if(f.nodes.some(n=>n.kind==='button'&&n.interaction.enabled&&/^Zero /.test(n.text??'')))throw Error('Passive fixture switch leaves zero action enabled');
records.push({width,height,shape,version,offset,code,destination:q.path,zero:zero[0].text,passiveSwitchDisabled:true,external:0});
}catch(e){errors.push({width,height,shape,version,offset,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Exact focus screen, read-only navigation into existing Z-only review for each work system. No origin action activated, no physical or external request.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==72)process.exitCode=1;
