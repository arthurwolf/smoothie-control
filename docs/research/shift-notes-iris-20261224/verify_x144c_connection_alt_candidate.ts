import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X144C-cloud-connection-alt-state-20261229';
const paths=[dir+'/candidate/connection-alt.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const cases=[['connected','Idle',1000,1000],['connected','Idle',1000,0],['connected','Unknown',1000,1000],['connected','',1000,1000],['connecting','Unknown',1000,0],['closing','Unknown',1000,0],['error','Unknown',1000,0],['disconnected','Unknown',1000,0],[undefined,'Unknown',0,0]];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const pi of [true,false])for(const [ix,[link,mode,timestamp,statusTime]] of cases.entries()){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',capabilities:{target_pi:pi},viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,...(link?{connection_state:link}:{}),machine_state:mode,timestamp,status_observed_at:statusTime,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'lathe',entry_screen:'connection-alt.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.kind==='text').map(n=>({id:n.id,text:n.text??null,bounds:n.bounds,clip:n.clip}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
 records.push({width,height,shape,pi,ix,link:link??null,mode,timestamp,statusTime,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,pi,ix,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-144-1 shared alternate connection screen link/mode and unsupported selection inference, synthetic state only; no transport/recovery/refresh activation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==108)process.exitCode=1;
