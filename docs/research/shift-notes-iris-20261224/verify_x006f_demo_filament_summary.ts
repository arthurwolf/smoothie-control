import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,encode,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X006F-cloud-demo-filament-summary-20261229/filament-guide.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const filament of [null,'Unknown','Loaded','Unloaded'])for(const operation of ['load','unload'])for(const state of ['paused','idle']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
 const q=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'isolated-seed.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(screen('isolated-seed',[{id:'guide',kind:'button',text:'Guide',events:{activate:[{kind:'navigate',target:'filament-guide.yaml',mode:'push',arguments:{operation,return_path:'history'}}]}}] as any,{initial_focus:'guide',session_defaults:{...(filament?{filament}:{}),demo_print:state,status:'Synthetic retained status'}} as any)))})));
 const n=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).find(e=>e.kind==='read_content');if(!n||n.path!=='filament-guide.yaml')throw Error('No guide request');
 f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,enabled:n.interaction.enabled}));
 records.push({width,height,shape,filament,operation,state,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,filament,operation,state,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Demo-only passive filament-guide summaries, operation route parameter only, never confirm load/unload; no external effects.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==96)process.exitCode=1;
