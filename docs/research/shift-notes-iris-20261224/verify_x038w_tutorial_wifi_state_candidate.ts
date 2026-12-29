import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X038W-cloud-tutorial-wifi-state-20261229';
const paths=[dir+'/wifi-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const nets=[{}, {state:'unknown'}, {state:'off'}, {state:'connected',ssid:'Synthetic network'}, {state:'connected'}, {state:'connecting'}, {state:'failed',error:'Synthetic issue'}, {state:'failed'}, {state:'no_credentials'}, {state:'disconnected'}];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const preference of [undefined,true,false])for(const [i,network] of nets.entries()){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 passive(d.send({kind:'host_root_changed',root:'network',value:network as any}));passive(d.send({kind:'host_root_changed',root:'settings',value:preference===undefined?{}:{wifi:{enabled:preference}}}));
 const n=passive(d.send({kind:'start',interface_id:'settings-example',entry_screen:'wifi.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>['state','details','enabled','scan'].includes(n.id)).map(n=>({id:n.id,text:n.text,enabled:n.interaction?.enabled}));
 records.push({width,height,shape,preference:preference??null,i,network,texts,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,preference,i,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-38-1 tutorial observed network vs preference display. No actual credentials, settings writes, scan or real network.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==180)process.exitCode=1;
