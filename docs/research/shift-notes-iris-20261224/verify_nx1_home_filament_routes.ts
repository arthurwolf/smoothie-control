import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY,type MachineSnapshot} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),home='examples/interface-sets/printer/home.yaml',candidate='docs/research/shift-notes-iris-20261224/NX1-printer-home-filament-v2-candidate.yaml',prep='examples/interface-sets/printer/print-preflight.yaml',target='shared/machine-v1/common/filament.yaml';
const files=[home,candidate,prep,'examples/shared-screens/machine-v1/common/filament.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(files.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height] of [[480,800],[800,480],[1024,600],[320,240]])for(const state of ['idle','running','paused'])for(const extruder of [true,false,null])for(const version of ['before','candidate']) {
 let d:Driver|undefined;try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape:'rect',orientation:height>width?'portrait':'landscape'}});
 const guard=(es:any[])=>{if(es.some(x=>['machine_request','plugin_request','setting_write','diagnostic'].includes(x.kind)))throw Error('Unexpected external or diagnostic effect '+JSON.stringify(es.map(x=>x.kind)));return es};
 const s:MachineSnapshot={session_id:1,connection_state:'connected',machine_state:state==='idle'?'Idle':state==='running'?'Run':'Hold',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state,path:'/sd/example.gcode'},interface_profile:{status:extruder!==null?'ready':'unknown',printer:extruder!==null,extruder,heated_bed:true}} as any;
 guard(d.send({kind:'machine_snapshot',snapshot:s}));const e=guard(d.send({kind:'start',interface_id:'printer',entry_screen:'home.yaml'})).find(x=>x.kind==='read_content');
 if(!e||e.kind!=='read_content')throw Error('No Home content request');
 let f=frame(guard(d.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(version==='before'?home:candidate,root)).bytes()})));
 const visible=f.nodes.find(n=>n.id==='home-filament');const expected=version==='candidate'&&width>=480&&extruder===true;
 if(Boolean(visible)!==expected)throw Error('Direct guard mismatch');
 function activate(id:string){let focus=frame(guard(d!.send({kind:'input',event:{kind:'focus',node_id:id,source:'button',timestamp:d!.now+1,repeat:false}})));if(focus.focus_id!==id)throw Error('Focus mismatch '+id);const res=guard(d!.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d!.now+1,repeat:false}}));const next=res.filter(x=>x.kind==='read_content');if(next.length!==1||next[0].kind!=='read_content')throw Error('One route expected');return next[0];}
 if(expected){const next=activate('home-filament');if(next.path!==target)throw Error('Direct target mismatch '+next.path);records.push({width,height,state,extruder,version,route:'direct',path:next.path,external:0});}
 else {const prepare=f.nodes.find(n=>n.text==='Prepare'&&n.interaction.enabled);if(!prepare)throw Error('Prepare absent');const next=activate(prepare.id);if(next.path!=='print-preflight.yaml')throw Error('Prepare route mismatch');f=frame(guard(d.send({kind:'content_loaded',key:next.key,path:next.path,bytes:await Bun.file(new URL(prep,root)).bytes()})));const fil=f.nodes.find(n=>n.text==='Filament');if(Boolean(fil)!==(extruder===true))throw Error('Existing Prepare Filament guard mismatch');if(fil){const req=activate(fil.id);if(req.path!==target)throw Error('Existing route target mismatch');records.push({width,height,state,extruder,version,route:'existing-prepare',path:req.path,external:0});}else records.push({width,height,state,extruder,version,route:'hidden',external:0});}
 }catch(e){errors.push({width,height,state,extruder,version,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:'Synthetic native route requests only; shared Filament screen never loaded, no heat/extrusion/job actions.',before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
