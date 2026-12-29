import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X059N-cloud-extensions-routes-20261229';
const families=['cnc','printer','laser','lathe','marlin','plotter','prusa','smoothie-glcd','universal'];
const paths=[...families.map(f=>dir+'/'+f+'.yaml'),dir+'/extensions.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const targets={'All tasks':'workspace-guide.yaml','Status':'status.yaml','Files':'jobs.yaml','All preparation':'prepare.yaml','Motion / offsets':'motion.yaml','Peripherals':'peripherals.yaml','Tune':'tune.yaml','Settings':'settings.yaml'};
const shared=await Bun.file(dir+'/extensions.yaml').bytes();
for(const [width,height,shape] of [[360,360,'round'],[240,240,'round']] as const)for(const family of families)for(const [label,target] of Object.entries({'Installed peripherals':'peripherals.yaml'})){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'}}} as any));
 const req=safe(d.send({kind:'start',interface_id:family,entry_screen:'extensions.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const alias=safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(dir+'/'+family+'.yaml').bytes()})).find(e=>e.kind==='read_content');if(!alias||alias.path!=='shared/machine-v1/extensions.yaml')throw Error('Wrong alias');
 const f=frame(safe(d.send({kind:'content_loaded',key:alias.key,path:alias.path,bytes:shared})));
 const options=f.nodes.filter(n=>n.kind==='button'&&(Object.keys(targets).includes(n.text??'')||n.text==='Installed peripherals')).map(n=>({id:n.id,text:n.text}));
 const node=options.find(o=>o.text===label);if(!node)throw Error('Missing label '+label+' '+JSON.stringify(options));
 const p=()=>({source:'button' as const,timestamp:d.now+1,repeat:false});
 const focused=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:node.id,...p()}})));
 const n=focused.nodes.find(n=>n.id===node.id);if(!n)throw Error('Missing focused node');
 const es=safe(d.send({kind:'input',event:{kind:'activate',...p()}}));
 const requested=es.filter(e=>e.kind==='read_content').map(e=>e.path);
 records.push({width,height,shape,family,label,target,actual:requested,id:node.id,focus:focused.focus_id,whole:n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height,options,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,family,label,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-59-1 exact nine actual aliases to shared extension menu, passive navigation requests for all eight labels; stop before child content, no device.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==18)process.exitCode=1;
