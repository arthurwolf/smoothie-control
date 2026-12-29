import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X014I-cloud-demo-live-internet-20261229';
const paths=[dir+'/live-iss.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const enabled of [true,false])for(const internet of ['online','offline','checking','unknown',undefined])for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 passive(d.send({kind:'host_root_changed',root:'network',value:internet===undefined?{}:{internet} as any}));passive(d.send({kind:'host_root_changed',root:'settings',value:{live:{enabled}} as any}));
 const n=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'live-iss.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 const result=passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()}));
 const rr=result.find(e=>e.kind==='render');const f=rr?.frame;
 const texts=f?.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text,kind:n.kind,enabled:n.interaction?.enabled}))??[];
 const diagnostics=result.filter(e=>e.kind==='diagnostic').map(e=>e.error);
 records.push({enabled,internet:internet??'omitted',width,height,shape,texts,diagnostics,externalForwarded:0});
 if(!f||diagnostics.length)errors.push({enabled,internet,width,height,shape,diagnostics});
 }catch(e){errors.push({enabled,internet,width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-14-1 synthetic offline, checking, missing and switch-off initial visibility only; no service, actual network, setting or command.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==60)process.exitCode=1;
