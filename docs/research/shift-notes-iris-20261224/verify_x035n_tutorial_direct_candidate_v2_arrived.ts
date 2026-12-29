import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X035N-cloud-tutorial-navigation-20261229';
const paths=[dir+'/prepare-candidate-v2.yaml',dir+'/home-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const n=passive(d.send({kind:'start',interface_id:'navigation-example',entry_screen:'prepare.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 const arrived=passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()}));const f=frame(arrived);
 const q=frame(passive(d.send({kind:'input',event:{kind:'focus',node_id:'back',source:'button',timestamp:d.now+1,repeat:false}})));if(q.focus_id!=='back')throw Error('Missing direct Back');
 const e=passive(d.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d.now+1,repeat:false}}));
 const reads=e.filter(z=>z.kind==='read_content');if(reads.length!==1||reads[0].path!=='home.yaml')throw Error('Direct Back target'); const home=frame(passive(d.send({kind:'content_loaded',key:reads[0].key,path:reads[0].path,bytes:await Bun.file(paths[1]).bytes()}))); if(home.nodes.find(z=>z.id==='title')?.text!=='Workshop')throw Error('Wrong direct return title');
 records.push({width,height,shape,homeTitle:home.nodes.find(z=>z.id==='title')?.text,title:f.nodes.find(n=>n.id==='title')?.text,notes:f.nodes.find(n=>n.id==='note')?.text,pathAfter:d.runtime.get_snapshot().screen_path,routeRequests:e.filter(z=>z.kind==='read_content'),diagnostics:e.filter(z=>z.kind==='diagnostic'),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Direct tutorial child entry and local Back only; no external request.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==6)process.exitCode=1;
