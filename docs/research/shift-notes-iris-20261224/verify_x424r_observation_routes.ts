import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),dir='docs/research/shift-notes-iris-20261224/X424R-cloud-observation-routes-20261229/',targets=['observation-center.yaml','axis-info.yaml','temperature.yaml','fan.yaml','spindle.yaml','probe.yaml','discovery.yaml'];
const paths=[...targets.map(x=>dir+x),'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),source=new Map(await Promise.all(targets.map(async p=>[p,await Bun.file(new URL(dir+p,root)).bytes()]))),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const profiles=[['none',[]],['extruder',['extruder']],['bed',['heated_bed']],['fan',['fan']],['spindle',['spindle']],['probe',['probe']],['all',['extruder','heated_bed','fan','spindle','probe']]] as const;
const route=(label:string)=>label==='Axis positions'?'axis-info.yaml':label.startsWith('Temperature')?'temperature.yaml':label==='Cooling fan'?'fan.yaml':label==='Spindle'?'spindle.yaml':label.startsWith('Probe')?'probe.yaml':label==='Detect machine'?'discovery.yaml':null;
for(const [width,height,shape] of sizes)for(const [profile,flags] of profiles){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};
  const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],...Object.fromEntries(['extruder','heated_bed','fan','spindle','probe'].map(k=>[k,(flags as readonly string[]).includes(k)]))}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'observation-center.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:source.get('observation-center.yaml')!})));
  const links=()=>f.nodes.filter(n=>n.kind==='button'&&route(n.text??''));
  const expected=['axis-info.yaml',...((flags as readonly string[]).some(x=>['extruder','heated_bed'].includes(x))?['temperature.yaml']:[]),...(flags as readonly string[]).filter(x=>['fan','spindle','probe'].includes(x)).map(x=>x+'.yaml'),'discovery.yaml'];
  const initial=links().map(n=>({id:n.id,label:n.text,path:route(n.text!)}));
  if(JSON.stringify(initial.map(n=>n.path))!==JSON.stringify(expected))throw Error('Wrong route set/order '+JSON.stringify(initial));
  let backFailures=0;
  for(const item of initial){
   const es=passive(d.send({kind:'input',event:{kind:'focus',node_id:item.id,...key()}}));if(es.some(e=>e.kind==='render'))f=frame(es);if(f.focus_id!==item.id)throw Error('Focus unavailable '+item.id);
   const nav=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(nav.length!==1||nav[0].path!==item.path)throw Error('Wrong route '+JSON.stringify(nav.map(x=>x.path)));
   const dest=frame(passive(d.send({kind:'content_loaded',key:nav[0].key,path:nav[0].path,bytes:source.get(item.path!)!})));if(!dest.nodes.length)throw Error('No target frame');
   f=frame(passive(d.send({kind:'input',event:{kind:'back',...key()}})));if(JSON.stringify(links().map(n=>route(n.text!)))!==JSON.stringify(expected))throw Error('Back wrong route list');if(f.focus_id!==item.id)backFailures++;
  }
  records.push({width,height,shape,profile,expected,actual:initial,routes:initial.length,backFailures,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,profile,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-424-2 profile-filtered observation route navigation only, no action on destination',before,stable,records,errors},null,2));if(errors.length||records.length!==42||!stable)process.exitCode=1;
