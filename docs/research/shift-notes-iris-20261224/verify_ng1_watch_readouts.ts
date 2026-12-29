import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),source='docs/research/shift-notes-iris-20261224/NG1-glcd-watch-v3-candidate.yaml',paths=[source,'examples/interface-sets/smoothie-glcd/home.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const m=(value:number|null,unit:string,validity='known')=>({value,unit,validity,observed_at:1000});
const cases=[
 ['mapped-zero',{X:'driveX',Y:'driveY',Z:'driveZ'},{driveX:m(0,'mm'),driveY:m(5,'inch'),driveZ:m(-3,'mm')},'idle',m(80,'percent'),['0 mm','5 inch','-3 mm'],null],
 ['legacy',null,{x:m(1,'mm'),y:m(2,'mm'),z:m(3,'mm')},'running',m(0,'percent'),['1 mm','2 mm','3 mm'],'0 %'],
 ['stale',null,{x:m(9,'mm','stale'),y:m(0,'controller_length'),z:m(8,'mm','unknown')},'running',m(23,'percent','stale'),['Stale','Unit unknown','No reading'],'Stale'],
 ['wrong-units',null,{x:m(4,'rpm'),y:m(2,'degree'),z:m(3,'')},'running',m(48,'rpm'),['Unit unknown','Unit unknown','Unit unknown'],'No reading'],
 ['absent-map',{X:'driveX',Z:'driveZ'},{x:m(7,'mm'),y:m(8,'mm'),driveZ:m(0,'mm')},'paused',m(110,'percent'),['No reading','No reading','0 mm'],'No reading'],
 ['negative-progress',null,{x:m(-0.5,'mm'),y:m(0,'in'),z:m(0,'mm')},'running',m(-1,'percent'),['-0.5 mm','0 in','0 mm'],'No reading'],
 ['unknown',null,{},'selected',m(90,'percent'),['No reading','No reading','No reading'],null],
 ['complete',null,{x:m(1,'mm'),y:m(3,'mm'),z:m(0,'mm')},'complete',m(100,'percent'),['1 mm','3 mm','0 mm'],null],
 ['conflict',null,{x:m(1,'mm'),y:m(3,'mm'),z:m(0,'mm')},'running',m(76.87,'percent','stale'),['1 mm','3 mm','0 mm'],'Stale'],
 ['missing-percent',null,{x:m(1,'mm'),y:m(3,'mm'),z:m(0,'mm')},'running',m(null,'percent'),['1 mm','3 mm','0 mm'],'No reading'],
] as const;
const before=await hashes(),records=[],errors=[];
for(const [width,height] of [[640,480],[800,480]])for(const [name,mapping,axes,state,percent,expected,reported] of cases){let d:Driver|undefined;try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape:'rect',orientation:'landscape'}});
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:name==='conflict'||state==='idle'?'Idle':'Run',timestamp:1000,capabilities:{},axes:{},work_axes:axes,...(mapping?{configured_axes:mapping}:{}),outputs:{},temperatures:{},alarms:[],job:{state,percent}} as any}));
 const q=safe(d.send({kind:'start',interface_id:'smoothie-glcd',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!q||q.kind!=='read_content')throw Error('source request absent');const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(source,root)).bytes()})));
 const n=(id:string)=>f.nodes.find(n=>n.id===id);const got=['X','Y','Z'].map(a=>n('watch-value-'+a)?.text);if(JSON.stringify(got)!==JSON.stringify(expected))throw Error(JSON.stringify({got,expected}));const progress=n('n13');if((progress?.text??null)!==reported)throw Error('progress '+progress?.text+' vs '+reported);
 const bar=n('n13-progress');if(Boolean(bar)!==Boolean(reported?.endsWith(' %')))throw Error('progress bar invalid');
 for(const a of ['X','Y','Z']){const v=n('watch-value-'+a);if(!v||JSON.stringify(v.bounds)!==JSON.stringify(v.clip))throw Error('position clipped '+a)}
 if(f.nodes.some(n=>n.kind==='button'&&JSON.stringify(n.bounds)!==JSON.stringify(n.clip)))throw Error('button clipped');
 records.push({width,height,name,got,reported,bar:Boolean(bar),external:0});
 }catch(e){errors.push({width,height,name,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Read-only synthetic native Watch measurements; mapped work axes, no real machine or button actions',before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
