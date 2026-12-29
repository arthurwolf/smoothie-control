import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,encode,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X013L-cloud-demo-leveling-count-20261229/leveling.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const keys=['checked_rear_left','checked_rear_right','checked_front_left','checked_front_right'];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(let mask=0;mask<16;mask++){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
 const bits=keys.map((k,i)=>(mask&(1<<i))!==0),seed=Object.fromEntries(keys.map((k,i)=>[k,bits[i]]));
 const q=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'isolated-seed.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(screen('isolated-seed',[],{session_defaults:seed} as any)))}));
 const n=passive(d.send({kind:'navigate',target:'leveling.yaml',mode:'push'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');let f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,enabled:n.interaction.enabled}));
 const mesh=f.nodes.find(n=>n.kind==='button'&&n.interaction.enabled&&(/Example mesh/i.test(n.text??'')||/View mesh/i.test(n.a11y?.label??'')));if(!mesh)throw Error('Example mesh unavailable');
 const x=passive(d.send({kind:'input',event:{kind:'focus',node_id:mesh.id,...key()}}));if(x.some(e=>e.kind==='render'))f=frame(x);if(f.focus_id!==mesh.id)throw Error('Focus missing');
 const reads=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(reads.length!==1||reads[0].path!=='mesh.yaml')throw Error('Wrong route '+JSON.stringify(reads));
 const vf=frame(passive(d.send({kind:'content_loaded',key:reads[0].key,path:reads[0].path,bytes:encode(JSON.stringify(screen('isolated-observer',[{kind:'text',id:'witness',bindings:{text:'concat(text(session.checked_rear_left), "/", text(session.checked_rear_right), "/", text(session.checked_front_left), "/", text(session.checked_front_right))'}}] as any,{parameters:{return_path:{values:["menu","history"],default:"menu"}}} as any)))})));
 records.push({width,height,shape,mask,bits,texts,buttons,target:reads[0].path,witness:vf.nodes.find(n=>n.id==='witness')?.text??null,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mask,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Demo-only leveling passively observed all 16 seeded corner combinations; Example mesh navigation only, no corner-check or machine actuation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==96)process.exitCode=1;
