import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,encode,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X018P-cloud-demo-paused-entry-20261229/paused.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
paths.push('docs/research/shift-notes-iris-20261224/X018P-cloud-demo-paused-entry-20261229/paused-candidate-v2.yaml');
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
for(const variant of ["before","candidate"])for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const mode of ['idle','missing','running','unknown','paused']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
 const q=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'isolated-seed.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(screen('isolated-seed',[],{session_defaults:{...(mode==='missing'?{}:{demo_print:mode}),filename:'Synthetic paused sample',progress:0}} as any)))}));
 const n=passive(d.send({kind:'navigate',target:'paused.yaml',mode:'push'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 let f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:variant==='before'?bytes:await Bun.file(paths[3]).bytes()})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,enabled:n.interaction.enabled}));
 // Corrective routes only, never Resume or Stop.
 const nextLabel=mode==='running'?'View printing':mode==='idle'||mode==='missing'?'Printer status':null;
 let target=null;let witness=null;
 if(nextLabel){const btn=f.nodes.find(n=>n.kind==='button'&&n.interaction.enabled&&(n.text===nextLabel||n.a11y?.label===nextLabel));if(btn){const x=passive(d.send({kind:'input',event:{kind:'focus',node_id:btn.id,...key()}}));if(x.some(e=>e.kind==='render'))f=frame(x);if(f.focus_id!==btn.id)throw Error('Focus missing');const reads=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(reads.length!==1)throw Error('Unexpected corrective route');target=reads[0].path;const vf=frame(passive(d.send({kind:"content_loaded",key:reads[0].key,path:target,bytes:encode(JSON.stringify(screen("isolated-observer",[{kind:"text",id:"witness",bindings:{text:'concat(session.demo_print ?? "idle", " / ", session.filename, " / ", text(session.progress))'}}] as any)))})));witness=vf.nodes.find(n=>n.id==="witness")?.text??null;}}
 records.push({variant,width,height,shape,mode,texts,buttons,target,witness,externalForwarded:0});
 }catch(e){errors.push({variant,width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'New direct demo-paused entry states, no simulated Resume/Stop/Print action, corrective UI routes only, no external effects.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==60)process.exitCode=1;
