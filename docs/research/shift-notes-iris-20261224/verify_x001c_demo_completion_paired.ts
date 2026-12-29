import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,encode,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X001C-cloud-demo-completion-20261229';
const paths=[dir+'/complete.yaml',dir+'/print-confirm.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
paths.push(dir+'/complete-candidate.yaml');
const before=await hashes(),complete=await Bun.file(paths[0]).bytes(),confirm=await Bun.file(paths[1]).bytes(),records:any[]=[],errors:any[]=[];
const cases=[['cube','Calibration cube','Calibration cube','20 min','20 min'],['boat','Benchy','Benchy','1 h 25 min','1 h 25 min'],['bracket','Bracket','Bracket','45 min','45 min'],['long','Synthetic long sample filename with final distinct suffix 09876','Synthetic long sample filename with final distinct suffix 09876','45 min','45 min'],['missing',null,'Calibration cube',null,'20 min'],['mismatch','Benchy','Bracket','1 h 25 min','45 min'],['duration-mismatch','Benchy','Benchy','1 h 25 min','45 min']];
for(const variant of ["before","candidate"])for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [mode,filename,chosen,duration,chosen_duration] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
 const q=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'isolated-seed.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(screen('isolated-seed',[],{session_defaults:{filename,chosen_filename:chosen,duration,chosen_duration,progress:100,demo_print:'idle'}} as any)))}));
 const n=passive(d.send({kind:'navigate',target:'complete.yaml',mode:'push'})).find(e=>e.kind==='read_content');if(!n)throw Error('No completion request');
 let f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:variant==='before'?complete:await Bun.file(paths[4]).bytes()})));
 const rows=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text}));const btn=f.nodes.find(n=>n.kind==='button'&&['Print again…','Review print…','Repeat unavailable'].includes(n.text??''));if(!btn)throw Error('No repeat/review '+JSON.stringify(rows));
 if(!btn.interaction.enabled){records.push({variant,width,height,shape,mode,filename,chosen,duration,chosen_duration,rows,button:btn.text,enabled:false,chooseAnother:!!f.nodes.find(n=>n.text==="Choose another file"&&n.interaction.enabled),externalForwarded:0});continue;}
 const x=passive(d.send({kind:'input',event:{kind:'focus',node_id:btn.id,...key()}}));if(x.some(e=>e.kind==='render'))f=frame(x);if(f.focus_id!==btn.id)throw Error('Focus missing');
 const reads=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(reads.length!==1||reads[0].path!=='print-confirm.yaml')throw Error('Unexpected route '+JSON.stringify(reads));
 const review=frame(passive(d.send({kind:'content_loaded',key:reads[0].key,path:reads[0].path,bytes:confirm})));
 records.push({variant,width,height,shape,mode,filename,chosen,duration,chosen_duration,rows,button:btn.text,enabled:true,review:review.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text})),externalForwarded:0});
 }catch(e){errors.push({variant,width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Demo-only completed identity and review navigation; real UI runtime, synthetic session only, never activate start or print, no machine effects',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==84)process.exitCode=1;
