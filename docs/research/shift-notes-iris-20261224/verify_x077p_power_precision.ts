import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X077P-cloud-power-precision-20261229';
const paths=[dir+'/live-power.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const m=(value:number|null,unit:string,validity='known',observed_at=1000)=>({value,unit,validity,observed_at});
const cases=[
 [m(0,'volt'),m(0.125,'ampere')],
 [m(12.25,'volt'),m(2,'ampere')],
 [m(12.3456,'volt'),m(2.1234,'ampere')],
 [m(-1,'volt'),m(1001,'ampere')],
 [m(5,'ampere'),m(2,'volt')],
 [m(5,'volt','stale',0),m(2,'ampere')],
 [m(5,'volt'),m(2,'ampere','stale',0)],
 [m(null,'volt'),m(0,'ampere')],
 [undefined,undefined],
 [m(1000,'volt'),m(0.01,'ampere')],
 ];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [ix,[voltage,current]] of cases.entries()){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},power:{state:'unknown',voltage,current}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'cnc',entry_screen:'live-power.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text,kind:n.kind}));
 records.push({width,height,shape,ix,voltage:voltage??null,current:current??null,texts,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,ix,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-77-1 passive per-channel precision, zero, invalid range/unit, stale/missing and complementary representations, no refresh or external connection.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==60)process.exitCode=1;
