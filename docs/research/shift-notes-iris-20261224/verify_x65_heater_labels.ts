import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),src='examples/interface-sets/cnc/heaters.yaml',candidate='docs/research/shift-notes-iris-20261224/X65-heater-stale-candidate.yaml';
const paths=[src,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height,shape] of [[800,480,'rect'],[256,144,'rect'],[640,172,'rect'],[360,360,'round']] as const)for(const version of ['before','candidate'])for(const mode of ['known','measured','target','both','missing','wrong','measured-missing','target-missing','large']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic','read_content'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
const snap=(mode:string,timestamp=1000)=>({session_id:1,connection_state:'connected',machine_state:'Idle',timestamp,capabilities:{},axes:{},outputs:{},alarms:[],job:{state:'idle'},temperatures:['missing','measured-missing'].includes(mode)?{}:{bed:{value:60,unit:mode==='wrong'?'rpm':'celsius',validity:['measured','both'].includes(mode)?'stale':'known',observed_at:1000}},targets:['missing','target-missing'].includes(mode)?{}:{bed:{value:mode==='large'?100000:70,unit:mode==='wrong'?'rpm':'celsius',validity:['target','both'].includes(mode)?'stale':'known',observed_at:1000}},interface_profile:{status:'ready',cnc:true,heated_bed:true,bed_output:'bed',bed_unit:'celsius',devices:[{id:'bed',kind:'heater',role:'bed',label:'Bed heater',unit:'celsius',controllable:false}],unmapped_count:0}});
safe(d.send({kind:'machine_snapshot',snapshot:snap(mode) as any}));
const q=d.send({kind:'start',interface_id:'cnc',entry_screen:'heaters.yaml'}).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(version==='before'?src:candidate,root)).bytes()})));
function check(m:string){const actual=f.nodes.find(n=>n.id==='heater_temperature_status_0'),target=f.nodes.find(n=>n.id==='heater_target_0');const expectedActual=['measured','both'].includes(m)?version==='before'?'Stale':'Measured stale':['missing','measured-missing'].includes(m)?'No reading':m==='wrong'?'Wrong unit':null;
const expectedTarget=['target','both'].includes(m)?'Target stale':['missing','target-missing'].includes(m)?'No target reading':m==='wrong'?'Target unit mismatch':m==='large'?'Target 100000 °C':'Target 70 °C';
if((actual?.text??null)!==expectedActual||target?.text!==expectedTarget)throw Error('Wrong heater states '+JSON.stringify({m,actual:actual?.text,target:target?.text,expectedActual,expectedTarget}));
if(actual?.interaction.focused||target?.interaction.focused)throw Error('readout focused unexpectedly');
return {mode:m,measured:actual?.text??null,target:target?.text,focusStops:f.nodes.filter(n=>n.kind==='button').map(n=>n.id),targetClipped:target.bounds.width!==target.clip.width||target.bounds.height!==target.clip.height};}
const initial=check(mode);f=frame(safe(d.send({kind:'machine_snapshot',snapshot:snap('known',1001) as any})));const recovered=check('known');
records.push({width,height,shape,version,mode,initial,recovered,external:0});
}catch(e){errors.push({width,height,shape,version,mode,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Exact native measured/target stale and missing labels, known recovery, no heater action. No full warning-tag proof; rejected native budget candidate.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==72)process.exitCode=1;
