import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,encode,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X021R-cloud-demo-review-facts-20261229/print-confirm-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [name,duration,nozzle,bed] of [['Calibration cube','20 min',200,60],['Benchy','55 min',235,80],['Bracket','1 h',0,0],['Long synthetic filename with a number 1234567890',undefined,205,undefined],[undefined,'15 min',undefined,60],[undefined,undefined,undefined,undefined],['','',0,0]]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const q=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'isolated-seed.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(screen('isolated-seed',[],{session_defaults:{...(nozzle===undefined?{}:{nozzle}),...(bed===undefined?{}:{bed}),...(name===undefined?{}:{chosen_filename:name}),...(duration===undefined?{}:{chosen_duration:duration}),demo_print:'idle'}} as any)))}));
 const n=passive(d.send({kind:'navigate',target:'print-confirm.yaml',mode:'push'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,enabled:n.interaction.enabled}));
 records.push({width,height,shape,name:name??null,duration:duration??null,nozzle:nozzle??null,bed:bed??null,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,name,duration,nozzle,bed,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Demo-only initial print review facts with synthetic names/durations and targets; no Start or preheat action, no actual machine.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==42)process.exitCode=1;
