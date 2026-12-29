import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X104T-cloud-tool-report-20261229';
const paths=[dir+'/candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const cases=[
[0,'index','known','ready',0,undefined],[5,'index','known','ready',2,undefined],[5,'index','known','ready',2,false],[1.5,'index','known','ready',2,false],[4,'mm','known','ready',2,false],[-1,'index','known','ready',2,false],[0,'index','stale','ready',2,false],[0,'index','known','loading',0,false],[0,'index','known','error',0,false],[null,'index','unknown','ready',2,undefined],[0,'index','known','ready',1,false]];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [ix,[value,unit,validity,status,count,cap]] of cases.entries()){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:cap===undefined?{}:{tool:cap},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},tool:{value,unit,validity,observed_at:1000},interface_profile:{status,source:'fixture',printer:true,extruder:count>0,tool_count:count,unmapped_count:0}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'printer',entry_screen:'tools.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text,kind:n.kind}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
 records.push({width,height,shape,ix,value,unit,validity,status,count,cap:cap??null,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,ix,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-104-1 tool-report validity and capability distinctions, passive synthetic report; never select any tool or activate an action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==66)process.exitCode=1;
