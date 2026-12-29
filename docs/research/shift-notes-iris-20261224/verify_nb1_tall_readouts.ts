import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),source='docs/research/shift-notes-iris-20261224/NB1-marlin-tall-info-v4-candidate.yaml',paths=[source,'examples/interface-sets/marlin/home.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const m=(value:number|null,unit:string,validity='known')=>({value,unit,validity,observed_at:1000});
const cases=[
 {id:'mapped-zero',map:{X:'x1',Y:'y1',Z:'z1'},work:{x1:m(0,'mm'),y1:m(2,'inch'),z1:m(-1,'mm')},status:'ready',ex:true,bed:true,temps:{ha:m(0,'celsius'),hb:m(60,'celsius')},state:'idle',percent:m(90,'percent'),pos:['X 0 mm','Y 2 inch','Z -1 mm'],heat:['0 °C','60 °C'],progress:null},
 {id:'stale-units',work:{x:m(9,'mm','stale'),y:m(4,'controller_length')},status:'ready',ex:true,bed:true,temps:{ha:m(201,'rpm'),hb:m(60,'celsius','stale')},state:'running',percent:m(40,'percent','stale'),pos:['X Stale','Y Unit unknown','Z No reading'],heat:['Unit unknown','Stale'],progress:'Reported progress · Stale'},
 {id:'all-unknown',work:{},status:'unknown',ex:false,bed:false,temps:{},state:'unknown',percent:m(80,'percent'),pos:null,heat:[null,null],progress:null},
 {id:'bed-only',work:{x:m(0,'mm'),z:m(2,'in')},status:'ready',ex:false,bed:true,temps:{hb:m(0,'celsius')},state:'running',percent:m(10,'percent'),pos:['X 0 mm','Y No reading','Z 2 in'],heat:[null,'0 °C'],progress:'Reported progress · 10 %'},
 {id:'no-heaters',work:{},status:'ready',ex:false,bed:false,temps:{},state:'selected',percent:m(80,'percent'),pos:null,heat:[null,null],progress:null},
 {id:'missing-map',map:{X:'x1',Z:'z1'},work:{x:m(9,'mm'),y:m(8,'mm'),z1:m(0,'mm')},status:'ready',ex:true,bed:true,temps:{ha:m(100,'celsius','unknown')},state:'running',percent:m(120,'percent'),pos:['X No reading','Y No reading','Z 0 mm'],heat:['No reading','No reading'],progress:'Reported progress · No reading'},
 {id:'paused-zero',work:{x:m(1,'mm'),y:m(3,'mm'),z:m(0,'mm')},status:'ready',ex:true,bed:true,temps:{ha:m(200,'celsius'),hb:m(50,'celsius')},state:'paused',percent:m(0,'percent'),pos:['X 1 mm','Y 3 mm','Z 0 mm'],heat:['200 °C','50 °C'],progress:'Reported progress · 0 %'},
 {id:'wrong-progress-unit',work:{x:m(1,'rpm')},status:'ready',ex:true,bed:false,temps:{ha:m(30,'celsius')},state:'running',percent:m(45,'rpm'),pos:['X Unit unknown','Y No reading','Z No reading'],heat:['30 °C',null],progress:'Reported progress · No reading'},
] as const;
const before=await hashes(),records=[],errors=[];
for(const width of [172,200])for(const c of cases){let d:Driver|undefined;try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height:640,shape:'rect',orientation:'portrait'}});
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:c.state==='unknown'?'Unknown':c.state==='idle'||c.state==='selected'?'Idle':'Run',timestamp:1000,capabilities:{},axes:{},work_axes:c.work,...('map'in c?{configured_axes:c.map}:{}),outputs:{},temperatures:c.temps,alarms:[],job:{state:c.state,percent:c.percent,path:c.state==='running'?'/sd/demo.gcode':''},interface_profile:{status:c.status,printer:c.status==='ready',extruder:c.ex,heated_bed:c.bed,hotend_output:'ha',bed_output:'hb'}} as any}));
 const e=safe(d.send({kind:'start',interface_id:'marlin',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!e||e.kind!=='read_content')throw Error('missing source');const f=frame(safe(d.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(source,root)).bytes()})));
 const node=(id:string)=>f.nodes.find(n=>n.id===id),txt=(id:string)=>node(id)?.text??null;
 const pos=c.pos?['X','Y','Z'].map(a=>txt('watch-pos-'+a)):null;
 if(JSON.stringify(pos)!==JSON.stringify(c.pos)||Boolean(node('watch-work-unknown'))!==(c.pos===null))throw Error('Position mismatch '+JSON.stringify({pos,expected:c.pos}));
 const heat=[txt('watch-hotend-value'),txt('watch-bed-value')];if(JSON.stringify(heat)!==JSON.stringify(c.heat))throw Error('Heater mismatch '+JSON.stringify({heat,expected:c.heat}));if(Boolean(node('watch-heaters-unknown'))!==(c.status==='unknown'))throw Error('Heater fallback mismatch');
 const progress=txt('watch-reported-progress');if(progress!==c.progress)throw Error('progress mismatch '+progress);
 if(Boolean(node('n13-progress'))!==Boolean(c.progress?.endsWith(' %')))throw Error('bar mismatch');
 if(f.nodes.some(n=>(n.kind==='button'||n.id.startsWith('watch-')&&n.text)&&JSON.stringify(n.bounds)!==JSON.stringify(n.clip)))throw Error('visible readout/control clipped');
 records.push({width,id:c.id,pos,heat,progress,external:0});
 }catch(e){errors.push({width,id:c.id,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Synthetic read-only native observations only, no physical heater, axis, job or navigation action.',before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
