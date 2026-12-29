import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver} from '../../../packages/core/src/test/runtime_helpers.ts';
for (const path of ['examples/interface-sets/universal/turning-preflight.yaml','docs/research/shift-notes-iris-20261224/X508-turning-preflight-status-candidate.yaml'])for(const lathe of [false,true]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width:800,height:480,shape:'rect'}});
 d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'error',lathe}} as any});
 const q=d.send({kind:'start',interface_id:'universal',entry_screen:'turning-preflight.yaml'}).find(e=>e.kind==='read_content');if(!q)throw Error('no read');
 const es=d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(path).bytes()});
 console.log(JSON.stringify({path,lathe,effects:es.filter(e=>e.kind!=='render'),texts:es.filter(e=>e.kind==='render').flatMap(e=>e.frame.nodes.filter(n=>n.text).map(n=>[n.id,n.text]))}));d.runtime.dispose()
}
