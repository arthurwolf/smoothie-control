import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,encode,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X017M-cloud-demo-position-facts-20261229/move-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [x,y,z] of [[undefined,undefined,undefined],[0,0,0],[220,220,250],[12.34,56.78,90.12],[undefined,0,250],[220,undefined,0],[0,220,undefined]]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const q=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'isolated-seed.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(screen('isolated-seed',[],{session_defaults:{...(x===undefined?{}:{x}),...(y===undefined?{}:{y}),...(z===undefined?{}:{z}),demo_print:'idle'}} as any)))}));
 const n=passive(d.send({kind:'navigate',target:'move.yaml',mode:'push'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,clip:n.clip,bounds:n.bounds}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,clip:n.clip,bounds:n.bounds,enabled:n.interaction.enabled}));
 records.push({width,height,shape,x:x??null,y:y??null,z:z??null,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,x,y,z,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Demo-only initial independent position display, boundary and fractional synthetic positions, no axis or reference activation, no real machine.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==42)process.exitCode=1;
