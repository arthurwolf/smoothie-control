import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X102T-cloud-temperature-target-facts-20261229';
const paths=[dir+'/temperature.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const m=(value:number|null,unit='celsius',validity='known')=>({value,unit,validity,observed_at:1000});
const cases=[
 [m(0),m(0),'paired'],[m(-2),m(123),'paired'],[m(123),undefined,'actual-only'],[m(123),m(0,'celsius','stale'),'target-stale'],
 [undefined,m(0),'target-only'],[m(99,'celsius','stale'),m(123),'actual-stale-target'],[m(99,'wrong'),m(0),'wrong-actual-target'],
 [m(0),m(100,'wrong'),'wrong-target'],[undefined,undefined,'none'],[m(50),m(60),'missing-id']];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [ix,[actual,target,scenario]] of cases.entries())if(ix===9){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const id=scenario==='missing-id'?'':'hot-map',bed=scenario==='missing-id'?'':'bed-map';
 const readings=actual?{[id||"unmapped"]:actual,[bed||"unmapped"]:actual}:{},targets=target?{[id||"unmapped"]:target,[bed||"unmapped"]:target}:{};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},outputs:{},temperatures:readings,targets,alarms:[],job:{state:'idle'},interface_profile:{status:'ready',printer:true,extruder:true,heated_bed:true,hotend_output:id,bed_output:bed,hotend_unit:'celsius',bed_unit:'celsius'}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'printer',entry_screen:'temperature.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text,kind:n.kind}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
 records.push({width,height,shape,ix,scenario,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,ix,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-102-1 passive named heater menu actual/target observations independently, synthetic mapping; never activate heater preset or any control.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==6)process.exitCode=1;
