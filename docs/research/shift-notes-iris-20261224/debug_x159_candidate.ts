import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url); const d=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:800,height:480,shape:'rect'}});
d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],interface_profile:{status:'loading',cnc:true,devices:[]}} as any});
const q=d.send({kind:'start',interface_id:'lathe',entry_screen:'motion-step-menu.yaml'}).find(e=>e.kind==='read_content')!;
const e=d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL('docs/research/shift-notes-iris-20261224/X159-axis-choice-fallback-candidate.yaml',root)).bytes()});
console.log(JSON.stringify(e.filter(e=>e.kind==='diagnostic'||e.kind==='machine_request')));
d.runtime.dispose();
