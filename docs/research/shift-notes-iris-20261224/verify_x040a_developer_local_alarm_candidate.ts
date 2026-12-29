import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X040A-cloud-developer-local-alarm-20261229';
const paths=[dir+'/alarm-latching-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const n=passive(d.send({kind:'start',interface_id:'trigger-examples',entry_screen:'alarm-latching.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 let f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 for(const [mode,action,latched,ack] of [['initial',null,false,true],['raise','raise',true,false],['clear','clear',true,true],['raise-again','raise',true,false],['clear-again','clear',true,true],['acknowledge','acknowledge',false,true]] as const){
 if(action){
 const focus=frame(passive(d.send({kind:'input',event:{kind:'focus',node_id:action,source:'button',timestamp:d.now+1,repeat:false}})));
 if(focus.focus_id!==action)throw Error('Local example focus '+action);
 f=frame(passive(d.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d.now+1,repeat:false}})));
 }
 const banner=f.nodes.find(n=>n.id==='banner')?.text??f.nodes.find(n=>n.id==='banner.message')?.text??null;
 const acknowledge=f.nodes.find(n=>n.id==='acknowledge')?.interaction?.enabled;
 const close=f.nodes.some(n=>n.id==='banner.close');
 records.push({width,height,shape,mode,latched,banner,acknowledge,close,externalForwarded:0});
 if(Boolean(banner)!==latched||acknowledge!==ack||close)errors.push({width,height,shape,mode,latched,banner,acknowledge,close});
 }
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-40-1 local-only alarm latch example (not controller alarm), local raise/clear/acknowledge only, no external action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==36)process.exitCode=1;
