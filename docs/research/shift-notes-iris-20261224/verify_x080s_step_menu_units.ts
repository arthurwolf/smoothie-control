import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X080S-cloud-step-menu-units-20261229';
const paths=[dir+'/motion-step-menu.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const axesSet=[{}, {X:'mm',Y:'mm'}, {X:'mm',B:'degree'}, {B:'degree'}, {A:'unknown'}, {X:'mm',A:'unknown'}, {X:'mm',Y:'degree'}];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const mode of ['fine','coarse'])for(const [ix,axisUnits] of axesSet.entries()){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const map=Object.fromEntries(Object.keys(axisUnits).map(k=>[k,'logical-'+k]));
 const axes=Object.fromEntries(Object.entries(axisUnits).map(([k,unit])=>[map[k],{value:0,unit,validity:'known',observed_at:1000}]));
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},configured_axes:map,axes,outputs:{},temperatures:{},alarms:[],job:{state:'idle'}}} as any));
 const caller={schema_version:'0.1',id:'x080-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open positioning',events:{activate:[{kind:'navigate',target:'motion-step-menu.yaml',mode:'push',arguments:{mode}}]}}]}};
 const req=safe(d.send({kind:'start',interface_id:'cnc',entry_screen:'entry.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 let f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
 const p=()=>({source:'button' as const,timestamp:d.now+1,repeat:false});
 safe(d.send({kind:'input',event:{kind:'focus',node_id:'open',...p()}}));const child=safe(d.send({kind:'input',event:{kind:'activate',...p()}})).find(e=>e.kind==='read_content');if(!child)throw Error('Missing menu');
 f=frame(safe(d.send({kind:'content_loaded',key:child.key,path:child.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
 records.push({width,height,shape,mode,ix,axisUnits,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,ix,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-80-1 shared positioning menu, actual passive summary and axis choices both modes, aliased synthetic axis units; stop before choosing any axis.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==84)process.exitCode=1;
