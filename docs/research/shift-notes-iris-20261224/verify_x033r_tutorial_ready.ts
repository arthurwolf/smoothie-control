import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X033R-cloud-tutorial-ready-20261229';
const paths=[dir+'/home.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const input of ['button','keyboard','touch'] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const n=safe(d.send({kind:'start',interface_id:'hello-example',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 let f=frame(safe(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 for(const cycle of [0,1,2]){
 if(cycle){
 if(input==='touch'){
 const hit=f.nodes.find(n=>n.id==='ready');if(!hit||!hit.interaction.enabled||hit.clip.width<=0||hit.clip.height<=0)throw Error('No local button clip');
 const x=hit.clip.x+hit.clip.width/2,y=hit.clip.y+hit.clip.height/2;
 safe(d.send({kind:'input',event:{kind:'pointer_down',id:1,x,y,source:'touch',timestamp:d.now+1,repeat:false}})); f=frame(safe(d.send({kind:'input',event:{kind:'pointer_up',id:1,x,y,source:'touch',timestamp:d.now+1,repeat:false}})));
 }else{
 const q=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:'ready',source:input,timestamp:d.now+1,repeat:false}})));if(q.focus_id!=='ready')throw Error('Local focus missing');
 f=frame(safe(d.send({kind:'input',event:{kind:'activate',source:input,timestamp:d.now+1,repeat:false}})));
 }
 }
 const r=f.nodes.find(n=>n.id==='result'),btn=f.nodes.find(n=>n.id==='ready');
 records.push({width,height,shape,input,cycle,result:r?.text??null,clip:r?.clip??null,bounds:r?.bounds??null,button:btn?.clip??null,screen:d.runtime.get_snapshot().screen_path,externalForwarded:0});
 if((r?.text??null)!==(cycle?'Ready':null)||d.runtime.get_snapshot().screen_path!=='home.yaml')errors.push({width,height,shape,input,cycle,result:r?.text});
 }
 }catch(e){errors.push({width,height,shape,input,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-33-1 local ready example, initial and repeated local state activation only, no external effects.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==54)process.exitCode=1;
