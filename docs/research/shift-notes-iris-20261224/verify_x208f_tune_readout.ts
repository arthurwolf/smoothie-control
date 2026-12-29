import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X208F-cloud-tune-override-readout-20261229';
const paths=[dir+'/tune-alt.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const obs=(value:any,unit='percent',validity='known')=>({value,unit,validity,observed_at:1000});
const cases=[['pair',obs(83.5),obs(119.25)],['flowMissing',null,obs(95)],['feedMissing',obs(98),null],['stale',obs(44,'percent','stale'),obs(50,'percent','stale')],['wrongUnit',obs(12,'rpm'),obs(77,'mm')],['negative',obs(-1),obs(-1)],['tooHigh',obs(1001),obs(10001)],['nullKnown',obs(null),obs(null)],['zeroReported',obs(0),obs(0)]];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const extruder of [true,false])for(const [mode,flow,feed] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Run',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'running'},overrides:{flow,feed},interface_profile:{status:'ready',source:'synthetic',printer:true,extruder,devices:[]}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'marlin',entry_screen:'tune-alt.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.kind==='text').map(n=>({id:n.id,text:n.text??null,bounds:n.bounds,clip:n.clip}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label,enabled:n.interaction.enabled}));
 records.push({width,height,shape,extruder,mode,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,extruder,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-208-1 independent Flow and Feed passive observation labels, no adjust/preset activation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==108)process.exitCode=1;
