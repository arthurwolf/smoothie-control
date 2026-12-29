import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[],errors=[];
const src='docs/research/shift-notes-iris-20261224/X432F-cloud-frame-20261229/pen-exact.yaml';
const paths=[src,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async x=>[x,createHash('sha256').update(await Bun.file(new URL(x,root)).bytes()).digest('hex')])))}
const before=await hashes(),source=await Bun.file(new URL(src,root)).bytes();
const m=(value:number,unit='mm',validity='known')=>({value,unit,validity,observed_at:1000});
const axes={left:m(-123456.125),right:m(0,'degree'),x:m(900),y:m(901)};
const mapping={X:'left',Y:'right'};
const valid=(n:number)=>m(n,'index');
const no=['No reading',null,null] as const;
const stale=['Stale',null,null] as const;
const cases=[
 {id:'frame-1',offset:valid(1),map:mapping,axes,expected:['G54','-123456.125 mm','0 degree']},
 {id:'frame-6',offset:valid(6),map:mapping,axes,expected:['G59','-123456.125 mm','0 degree']},
 {id:'frame-7',offset:valid(7),map:mapping,axes,expected:['G59.1','-123456.125 mm','0 degree']},
 {id:'frame-9',offset:valid(9),map:mapping,axes,expected:['G59.3','-123456.125 mm','0 degree']},
 {id:'fraction',offset:valid(1.5),map:mapping,axes,expected:no},
 {id:'zero-frame',offset:valid(0),map:mapping,axes,expected:no},
 {id:'too-high',offset:valid(10),map:mapping,axes,expected:no},
 {id:'negative-frame',offset:valid(-1),map:mapping,axes,expected:no},
 {id:'stale-frame',offset:m(2,'index','stale'),map:mapping,axes,expected:stale},
 {id:'unknown-frame',offset:m(2,'index','unknown'),map:mapping,axes,expected:no},
 {id:'missing-frame',offset:undefined,map:mapping,axes,expected:no},
 {id:'single-axis',offset:valid(2),map:{X:'left'},axes,expected:['G55','-123456.125 mm','Not mapped']},
 {id:'explicit-empty-map',offset:valid(2),map:{},axes,expected:['G55','Not mapped','Not mapped']},
 {id:'absent-map',offset:valid(2),map:undefined,axes,expected:['G55','900 mm','901 mm']},
 {id:'stale-axis',offset:valid(2),map:mapping,axes:{...axes,left:m(17,'mm','stale')},expected:['G55','Stale','0 degree']},
 {id:'no-unit',offset:valid(2),map:mapping,axes:{...axes,right:m(0,'')},expected:['G55','-123456.125 mm','Unit unknown']},
 {id:'missing-axis',offset:valid(2),map:mapping,axes:{left:m(0),y:m(901)},expected:['G55','0 mm','No reading']},
 {id:'unknown-axis',offset:valid(2),map:mapping,axes:{...axes,right:m(0,'mm','unknown')},expected:['G55','-123456.125 mm','No reading']},
 {id:'missing-work-data',offset:valid(2),map:mapping,axes:{},expected:['G55','No reading','No reading']},
] as const;
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
for(const [width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 let ts=1000;
 function snap(c:typeof cases[number]){return {session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:++ts,status_observed_at:ts,capabilities:{},axes:{},machine_axes:{left:m(555),right:m(556),x:m(557),y:m(558)},work_axes:c.axes,configured_axes:c.map,work_offset:c.offset,outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',plotter:true}} as any}
 safe(d.send({kind:'machine_snapshot',snapshot:snap(cases[0])}));
 const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'pen.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No initial content');
 let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:source})));
 const identity=f.screen_instance_id;
 const routes=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label,enabled:n.interaction.enabled}));
 for(const c of cases){
  try{
   const e=safe(d.send({kind:'machine_snapshot',snapshot:snap(c)}));if(e.some(q=>q.kind==='read_content'))throw Error('Automatic navigation');f=frame(e);
   if(f.screen_instance_id!==identity)throw Error('Changed screen');
   const got=[f.nodes.find(n=>n.id==='n7.value'||n.id==='n6.value')?.text??null,f.nodes.find(n=>n.id==='drawing_x.value_mono')?.text??null,f.nodes.find(n=>n.id==='drawing_y.value_mono')?.text??null];
   if(JSON.stringify(got)!==JSON.stringify(c.expected))throw Error(JSON.stringify({expected:c.expected,got,nodes:f.nodes.filter(n=>n.text).map(n=>[n.id,n.text])}));
   const controls=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label,enabled:n.interaction.enabled}));
   if(JSON.stringify(routes)!==JSON.stringify(controls))throw Error('Route or enabled guard changed');
   records.push({width,height,shape,case:c.id,frame:got[0],x:got[1],y:got[2],routeCount:routes.length,external:0});
  }catch(e){errors.push({width,height,shape,case:c.id,error:String(e)})}
 }
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d?.runtime.dispose();}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Original astra-432-1/2 independent current-frame and work-coordinate display behavior. Exact native engine, passive synthetic snapshots only. No actuation, no actual layout/pixel/hardware qualification.',before,stable,records,errors},null,2));if(errors.length||records.length!==sizes.length*cases.length||!stable)process.exitCode=1;
