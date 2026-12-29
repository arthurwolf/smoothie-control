import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X108Z-cloud-home-offset-local-draft-20261229';
const paths=[dir+'/z-offset.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [value,commit] of [[null,true],['0',true],['-0.1',true],['0.1',true],['-50',true],['50',true],['51',true],['-51',true],['1.2',false]] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{z_offset:true},configured_axes:{Z:'z'},axes:{z:{value:0,unit:'mm',validity:'known',observed_at:1000}},outputs:{},temperatures:{},alarms:[],job:{state:'idle'}}} as any));
 const n=safe(d.send({kind:'start',interface_id:'cnc',entry_screen:'z-offset.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No source');
 const initial=frame(safe(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 const read=(f:any)=>({field:f.nodes.find((n:any)=>n.id==='z_offset')?.value??null,texts:f.nodes.filter((n:any)=>n.text).map((n:any)=>({id:n.id,text:n.text})),buttons:f.nodes.filter((n:any)=>n.kind==='button').map((n:any)=>({id:n.id,text:n.text,enabled:n.interaction.enabled,a11y:n.a11y?.label}))});
 const input=()=>({source:'keyboard' as const,timestamp:d.now+1,repeat:false});
 const q=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:'z_offset',...input()}})));if(q.focus_id!=='z_offset')throw Error('Focus missing');
 const typing=value===null?[]:safe(d.send({kind:'input',event:{kind:'text',text:value,edit_mode:'replace',...input()}}));
 const terminal=safe(d.send({kind:'input',event:commit?{kind:'key',key:'Enter',modifiers:[],pressed:true,...input()}:{kind:'back',...input()}}));
 const f=frame(terminal);const diag=[...typing,...terminal].filter(e=>e.kind==='diagnostic').map(e=>e.error);
 records.push({width,height,shape,value,commit,initial:read(initial),terminal:read(f),diagnostics:diag,screen:d.runtime.get_snapshot().screen_path,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,value,commit,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-108-1 isolated home Z offset local numeric editor with synthetic positive observation/capability; passive Apply state only, never focus or activate Apply or any real machine action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==54)process.exitCode=1;
