import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,encode,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X022P-cloud-demo-print-progress-20261229/printing.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
paths.push('docs/research/shift-notes-iris-20261224/X022P-cloud-demo-print-progress-20261229/printing-candidate.yaml');
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const cases=[['idle','idle',0,'Synthetic print'],['missing-state',null,0,'Synthetic print'],['unknown','unknown',0,'Synthetic print'],...([0,49,50,100,-1,101,null].map(v=>['running-'+v,'running',v,'Synthetic print'])),['running-missing-file','running',50,null],['paused','paused',0,'Synthetic print']];
for(const variant of ["before","candidate"])for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [mode,state,progress,filename] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const q=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'isolated-seed.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(screen('isolated-seed',[],{session_defaults:{...(state?{demo_print:state}:{}),...(filename?{filename}:{}),...(progress===null?{}:{progress})}} as any)))}));
 const n=passive(d.send({kind:'navigate',target:'printing.yaml',mode:'push'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:variant==='before'?bytes:await Bun.file(paths[3]).bytes()})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,enabled:n.interaction.enabled}));
 const progressNodes=f.nodes.filter(n=>/progress/i.test(n.a11y?.label??'')||/progress/i.test(n.id)).map(n=>({id:n.id,kind:n.kind,text:n.text??null,label:n.a11y?.label??null}));
 records.push({variant,width,height,shape,mode,state,progress,filename,texts,buttons,progressNodes,externalForwarded:0});
 }catch(e){errors.push({variant,width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Demo-only printing direct-entry state and progress readout, no actions or external effects.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==144)process.exitCode=1;
