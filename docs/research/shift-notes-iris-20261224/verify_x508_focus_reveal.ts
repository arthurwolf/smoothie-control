import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const records=[],errors=[];
for(const [width,height,shape] of [[240,240,'round'],[256,144,'rect']] as const)for(const version of ['before','candidate']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'error',lathe:true}} as any}));
 const q=safe(d.send({kind:'start',interface_id:'universal',entry_screen:'turning-preflight.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('no source');
 let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(version==='before'?'examples/interface-sets/universal/turning-preflight.yaml':'docs/research/shift-notes-iris-20261224/X508-turning-preflight-status-candidate.yaml').bytes()})));
 const target=f.nodes.find(n=>n.kind==='button'&&n.text==='Choose file');if(!target)throw Error('Missing original Choose file');
 f=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:target.id,source:'button',repeat:false,timestamp:d.now+1}})));
 const chosen=f.nodes.find(n=>n.id===target.id);if(f.focus_id!==target.id||!chosen)throw Error('Cannot focus original Choose file');
 records.push({width,height,shape,version,initial:target.clip,focused:chosen.clip,bounds:chosen.bounds,visible:chosen.clip.height>=chosen.bounds.height-1&&chosen.clip.width>=chosen.bounds.width-1,external:0});
 }catch(e){errors.push({width,height,version,error:String(e)})}finally{d.runtime.dispose()}
}
console.log(JSON.stringify({records,errors},null,2));if(errors.length||records.length!==4)process.exitCode=1;
