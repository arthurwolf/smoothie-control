import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),records=[],errors=[];
const src='examples/interface-sets/marlin/coordinate-g59-1.yaml',cand='docs/research/shift-notes-iris-20261224/X181-marlin-coordinate-fallback-candidate.yaml';
const m=(value:number)=>({value,unit:'mm',validity:'known',observed_at:1000});
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)
for(const mode of ['missing','stale','fractional','invalid','other6','active','other8'])for(const version of ['current','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{work_offset:true},axes:{x:m(11),y:m(22),z:m(33)},work_axes:{x:m(11),y:m(22),z:m(33)},configured_axes:{X:'x',Y:'y',Z:'z'},work_offset:mode==='missing'?undefined:{value:mode==='fractional'?7.5:mode==='invalid'?10:mode==='other6'?6:mode==='other8'?8:7,unit:'',validity:mode==='stale'?'stale':'known',observed_at:1000},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',printer:true}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const q=safe(d.send({kind:'start',interface_id:'marlin',entry_screen:'coordinate-g59-1.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No content route');
let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(version==='current'?src:cand,root)).bytes()})));
const values=(x:any)=>x.nodes.filter((n:any)=>n.kind==='text'&&['11 mm','22 mm','33 mm'].includes(n.text)).map((n:any)=>n.text).sort();
const want=mode==='active'?['11 mm','22 mm','33 mm']:[];
if(JSON.stringify(values(f))!==JSON.stringify(want))throw Error('Incorrect coordinate presentation '+JSON.stringify(values(f)));
const checkActions=(x:any)=>{for(const t of ['Select G59.1','Set G59.1 origin…'])if(!x.nodes.some((n:any)=>n.kind==='button'&&n.text===t))throw Error('Action missing '+t);};
checkActions(f);
if(version==='candidate'){
 const reasons=f.nodes.filter(n=>n.kind==='text'&&['Active system stale','Active system unknown','G59.1 not active'].includes(n.text??''));
 const expected=mode==='active'?null:mode==='stale'?'Active system stale':['other6','other8'].includes(mode)?'G59.1 not active':'Active system unknown';
 if(reasons.length!==(expected?1:0)||expected&&reasons[0].text!==expected)throw Error('Unknown reason '+JSON.stringify(reasons.map(n=>n.text)));
 if(mode!=='active'&&f.nodes.some(n=>n.kind==='text'&&String(n.text).endsWith(' position')))throw Error('Inactive position group still visible');
}
const instance=f.screen_instance_id;
const effects=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1001,work_offset:{value:7,unit:'',validity:'known',observed_at:1001}} as any}));
if(effects.some(e=>e.kind==='read_content'))throw Error('Auto-navigation on correction');
const recovered=frame(effects);if(recovered.screen_instance_id!==instance||JSON.stringify(values(recovered))!==JSON.stringify(['11 mm','22 mm','33 mm']))throw Error('Passive active-frame recovery failed');
checkActions(recovered);
records.push({width,height,shape,mode,version,observed:values(f),recovered:values(recovered),external:0});
}catch(e){errors.push({width,height,shape,mode,version,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Passive synthetic coordinate readout and work-system observation only; no selection/zero/action activation.',records,errors},null,2));if(errors.length||records.length!==84)process.exitCode=1;
