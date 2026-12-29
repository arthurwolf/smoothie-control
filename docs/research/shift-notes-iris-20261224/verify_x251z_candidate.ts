import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X251Z-cloud-printer-zero-scope-20261229';
const paths=[dir+'/candidate/zero-g59-1.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const m={value:1,unit:'mm',validity:'known',observed_at:1000};
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const scope of ['all','z'])for(const map of ['empty','z','xyz']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const axes=map==='empty'?{}:map==='z'?{z:m}:{x:m,y:m,z:m};const cfg=map==='empty'?{}:map==='z'?{Z:'z'}:{X:'x',Y:'y',Z:'z'};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{work_offset:true},axes,configured_axes:cfg,work_offset:{value:7,unit:'wcs',validity:'known',observed_at:1000},outputs:{},temperatures:{},alarms:[],job:{state:'unknown'},interface_profile:{status:'ready',source:'synthetic',printer:true,devices:[]}}} as any));
 const caller={schema_version:'0.1',id:'x251-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open scope',events:{activate:[{kind:'navigate',target:'zero-g59-1.yaml',mode:'push',arguments:{scope}}]}}]}};
 const req=safe(d.send({kind:'start',interface_id:'printer',entry_screen:'x251-entry.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
 const p=()=>({source:'button' as const,timestamp:d.now+1,repeat:false});
 safe(d.send({kind:'input',event:{kind:'focus',node_id:'open',...p()}}));
 const q=safe(d.send({kind:'input',event:{kind:'activate',...p()}})).find(e=>e.kind==='read_content');if(!q||q.path!=='zero-g59-1.yaml')throw Error('Wrong entry');
 const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(paths[0]).bytes()})));
 const nodes=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text??null,enabled:n.interaction.enabled}));
 const text=f.nodes.filter(n=>n.kind==='text'&&/G59.1|scope|origin/.test(n.text??'')).map(n=>({id:n.id,text:n.text??null}));
 records.push({width,height,shape,scope,map,nodes,text,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,scope,map,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-251-6 Printer Zero G59.1 scope explanation via synthetic caller. Never activate any zero control.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==36)process.exitCode=1;
