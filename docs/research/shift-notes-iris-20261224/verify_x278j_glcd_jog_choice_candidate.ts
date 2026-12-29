import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X278J-cloud-glcd-jog-choice-20261229';
const paths=[dir+'/candidate.yaml',dir+'/motion-alt.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const value of [10,1,.1,.01]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',printer:true,devices:[]}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'smoothie-glcd',entry_screen:'jog-increment.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const node=f.nodes.find(n=>n.kind==='button'&&n.text===value+' mm');if(!node)throw Error('Missing local step');
 const p=()=>({source:'button' as const,timestamp:d.now+1,repeat:false});const focused=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:node.id,...p()}})));
 const n=focused.nodes.find(x=>x.id===node.id);if(!n)throw Error('Missing focus target');
 const nav=safe(d.send({kind:'input',event:{kind:'activate',...p()}})).filter(e=>e.kind==='read_content');if(nav.length!==1||nav[0].path!=='shared/machine-v1/common/motion-alt.yaml')throw Error('Wrong local motion route');
 const next=frame(safe(d.send({kind:'content_loaded',key:nav[0].key,path:nav[0].path,bytes:await Bun.file(paths[1]).bytes()})));
 const back=safe(d.send({kind:'input',event:{kind:'back',...p()}}));let ret;
 if(back.some(e=>e.kind==='read_content')){const q=back.find(e=>e.kind==='read_content');if(q.path!=='jog-increment.yaml')throw Error('Wrong back');ret=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(paths[0]).bytes()})));}else ret=frame(back);
 const captions=(f:any)=>f.nodes.filter((n:any)=>n.id==='session_step_caption').map((n:any)=>({text:n.text,whole:n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height}));
 const c=captions(ret);if(width===800&&(c.length!==1||c[0].text!=='Session step: '+value+' mm'||!c[0].whole))throw Error('Session value missing or clipped '+JSON.stringify(c));if(width!==800&&c.length)throw Error('Unexpected compact caption'); records.push({width,height,shape,value,id:node.id,focus:focused.focus_id,whole:n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height,route:nav[0].path,initial:captions(f),after:captions(ret),backFocus:ret.focus_id,backButtons:ret.nodes.filter((n:any)=>n.kind==='button').map((n:any)=>({id:n.id,text:n.text,enabled:n.interaction.enabled})),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,value,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-278-2 GLCD local session increment choice, exact motion destination loaded with no configured axes, Back; no jog or machine action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==24)process.exitCode=1;
