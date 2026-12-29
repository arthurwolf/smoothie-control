import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,encode,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X025S-cloud-demo-stop-review-20261229/stop-confirm.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const cases=[['idle','idle',0,'Synthetic print'],['missing',null,0,'Synthetic print'],['unknown','unknown',0,'Synthetic print'],['running-zero','running',0,'Synthetic print'],['running-100','running',100,'Synthetic print'],['running-missing','running',null,'Synthetic print'],['paused-zero','paused',0,'Synthetic print'],['paused-long','paused',50,'Long synthetic filename distinct suffix 12345'],['paused-missing-file','paused',50,null],['invalid-progress','running',101,'Synthetic print']];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [mode,state,progress,filename] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const q=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'isolated-seed.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(screen('isolated-seed',[],{session_defaults:{...(state?{demo_print:state}:{}),...(filename?{filename}:{}),...(progress===null?{}:{progress})}} as any)))}));
 const n=passive(d.send({kind:'navigate',target:'stop-confirm.yaml',mode:'push'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,enabled:n.interaction.enabled}));
 const action=buttons.find(n=>n.text==='Stop simulated job'||n.label==='Stop simulated job');
 records.push({width,height,shape,mode,state,progress,filename,texts,buttons,stopEnabled:action?.enabled??false,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Demo-only stop review direct-entry displayed identity/progress and enablement, no Stop or any other activation, no external effect.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==60)process.exitCode=1;
