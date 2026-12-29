import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X035N-cloud-tutorial-navigation-20261229';
const paths=[dir+'/home-candidate.yaml',dir+'/prepare-candidate-v2.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const input of ['button','keyboard','touch'] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const n=passive(d.send({kind:'start',interface_id:'navigation-example',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 let f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 function inputAction(id:string){
 const hit=f.nodes.find(n=>n.id===id); if(!hit||!hit.interaction.enabled)throw Error('Missing button '+id);
 if(input==='touch'){
 const x=hit.clip.x+hit.clip.width/2,y=hit.clip.y+hit.clip.height/2;if(hit.clip.width<=0||hit.clip.height<=0)throw Error('Empty button clip');
 const down=passive(d.send({kind:'input',event:{kind:'pointer_down',id:1,x,y,source:'touch',timestamp:d.now+1,repeat:false}}));
 if(down.some(e=>e.kind==='read_content'))throw Error('Premature navigation');
 return passive(d.send({kind:'input',event:{kind:'pointer_up',id:1,x,y,source:'touch',timestamp:d.now+1,repeat:false}}));
 }
 const ff=frame(passive(d.send({kind:'input',event:{kind:'focus',node_id:id,source:input,timestamp:d.now+1,repeat:false}})));if(ff.focus_id!==id)throw Error('Focus '+id);
 return passive(d.send({kind:'input',event:{kind:'activate',source:input,timestamp:d.now+1,repeat:false}}));
 }
 for(const cycle of [1,2]){
 const pushes=inputAction('prepare').filter(e=>e.kind==='read_content');if(pushes.length!==1||pushes[0].path!=='prepare.yaml')throw Error('Wrong target');
 const read=pushes[0];f=frame(passive(d.send({kind:'content_loaded',key:read.key,path:read.path,bytes:await Bun.file(paths[1]).bytes()})));
 const childTitle=f.nodes.find(n=>n.id==='title')?.text;const note=f.nodes.find(n=>n.id==='note')?.text;
 const returned=inputAction('back');const reads=returned.filter(e=>e.kind==='read_content');if(reads.length)throw Error('Unexpected reread');
 f=frame(returned);const title=f.nodes.find(n=>n.id==='title')?.text;
 records.push({width,height,shape,input,cycle,pushed:read.path,childTitle,note,returned:title,focus:f.focus_id??null,externalForwarded:0});
 if(title!=='Workshop'||note!=='Local navigation tutorial'||f.focus_id!=='prepare')errors.push({width,height,shape,input,cycle,title,note,focus:f.focus_id});
 }
 }catch(e){errors.push({width,height,shape,input,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-35-1 tutorial home/child route and focus restoration, two cycles per keyboard/button/touch, no machine or actual operation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==36)process.exitCode=1;
