import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X058D-cloud-discovery-tristate-20261229';
const paths=[dir+'/discovery.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const names=['printer','cnc','laser','plotter','lathe','extruder','heated_bed','spindle','probe','fan'];
const labels=['Printer','CNC','Laser','Plotter','Lathe','Extruder','Heated bed','Spindle','Probe','Fan'];
const profiles=[...Array.from({length:3},(_,i)=>Object.fromEntries(names.map((n,j)=>[n,[true,false,null][(i+j)%3]]))),Object.fromEntries(names.map(n=>[n,true])),Object.fromEntries(names.map(n=>[n,false])),{}];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const cap of [true,false,undefined])for(const [ix,p] of profiles.entries()){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected external or diagnostic effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const snapshot={session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:cap===undefined?{}:{'query.machine_config':cap},axes:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'/synthetic/config',...p}} as any;
 safe(d.send({kind:'machine_snapshot',snapshot}));
 const req=safe(d.send({kind:'start',interface_id:'cnc',entry_screen:'discovery.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text,kind:n.kind}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
 const flags=Object.fromEntries(names.map((n,j)=>[n,{expected:p[n]===true?'detected':p[n]===false?'negative':'unreported',positive:texts.some(x=>x.kind==='chip'&&x.text===labels[j]),negative:texts.some(x=>x.text.startsWith('Not detected ·')&&x.text.split(' · ').includes(labels[j])),unknown:texts.some(x=>x.text.startsWith('Not reported ·')&&x.text.split(' · ').includes(labels[j]))}]));
 records.push({width,height,shape,cap:cap??null,ix,flags,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,cap:cap??null,ix,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-58-1 tri-state discovery flags; passive synthetic reported profile, no request activation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==108)process.exitCode=1;
