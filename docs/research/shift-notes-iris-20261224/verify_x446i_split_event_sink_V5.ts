import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),records=[],errors=[];
const p='docs/research/shift-notes-iris-20261224/X446I-cloud-identity-20261229/';
const paths=[p+'spindles-split-candidate.yaml',p+'spindle-indexed-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async x=>[x,createHash('sha256').update(await Bun.file(new URL(x,root)).bytes()).digest('hex')])))}
const before=await hashes(),list=await Bun.file(new URL(paths[0],root)).bytes(),detail=await Bun.file(new URL(paths[1],root)).bytes();
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const device=(id:string,label:string,unit='rpm')=>({kind:'spindle',id,label,unit,role:'spindle',controllable:true});
const A=device('fixture-spindle-a','Fixture A','normalized'),B=device('fixture-spindle-b','Fixture B'),C=device('fixture-spindle-c','Fixture C');
// This tool has NO MachineService/transport implementation, no adapter, no routing to host.
// It deliberately intercepts returned effects in pure memory and never dispatches/forwards them.
// Only the positive fake-sink control case is allowed one synthetic typed zero intent.
for(const [width,height,shape] of sizes)for(const scenario of ['positive-fake-sink','focused-reorder','held-pointer-reorder','focused-remove','focused-profile-loss','focused-disconnect'] as const){
 let d:Driver|undefined;try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
  let t=1000;const emitted:any[]=[];
  const sink=(effects:any[],source:string,allow=false)=>{
   const requests=effects.filter(e=>e.kind==='machine_request');
   for(const e of requests)emitted.push({source,intent:e.intent}); // drop; no actual sink/transport invocation
   if(effects.some(e=>['plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('unexpected nonlocal effect '+JSON.stringify(effects.filter(e=>['plugin_request','setting_write','diagnostic'].includes(e.kind))));
   if(requests.length&&!allow)throw Error('unexpected intercepted machine intent '+JSON.stringify(requests.map(e=>e.intent)));
   return effects.filter(e=>e.kind!=='machine_request');
  };
  const snap=(devices:any[]=[A,B,C],status='ready',flag=true,connection_state='connected')=>({session_id:1,connection_state,machine_state:'Idle',timestamp:++t,status_observed_at:t,capabilities:{set_output:true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status,source:'synthetic',spindle:flag,cnc:true,spindle_output:A.id,spindle_unit:A.unit,devices,tool_count:1,unmapped_count:0}} as any);
  sink(d.send({kind:'machine_snapshot',snapshot:snap()}),'initial observation');
  const q=sink(d.send({kind:'start',interface_id:'universal-small',entry_screen:'spindles.yaml'}),'start').find(e=>e.kind==='read_content');if(!q)throw Error('No list');
  let f=frame(sink(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:list}),'list load'));
  const pick=f.nodes.find(n=>n.kind==='button'&&n.text==='Fixture B');if(!pick||!pick.interaction.enabled)throw Error('no B row');
  const focus=(id:string)=>{const e=sink(d!.send({kind:'input',event:{kind:'focus',node_id:id,source:'button',repeat:false,timestamp:d!.now+1}}),'focus-only');if(e.some(x=>x.kind==='render'))f=frame(e);if(f.focus_id!==id)throw Error('focus missing '+id)};
  focus(pick.id);
  const r=sink(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}}),'selection nav').find(e=>e.kind==='read_content'&&e.path==='spindle-indexed.yaml');if(!r)throw Error('wrong route');
  f=frame(sink(d.send({kind:'content_loaded',key:r.key,path:r.path,bytes:detail}),'indexed load'));
  const off=f.nodes.find(n=>n.kind==='button'&&n.text==='Off');if(!off||!off.interaction.enabled)throw Error('valid synthetic Off not enabled; test vacuous '+JSON.stringify(f.nodes.filter(n=>n.kind==='button').map(n=>[n.text,n.interaction.enabled])));
  focus(off.id);const focused=f.nodes.find(n=>n.id===off.id)!;
  if(scenario==='positive-fake-sink'){
   sink(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}}),'positive intercepted zero only',true);
   if(emitted.length!==1||emitted[0].intent.kind!=='set_output'||emitted[0].intent.output_id!==B.id||emitted[0].intent.value!==0||emitted[0].intent.unit!=='rpm')throw Error('wrong fake positive sink '+JSON.stringify(emitted));
  }else{
   const x=focused.bounds.x+focused.bounds.width/2,y=focused.bounds.y+focused.bounds.height/2;
   if(scenario==='held-pointer-reorder'){
    if(focused.clip.width<focused.bounds.width||focused.clip.height<focused.bounds.height)throw Error('pointer target clipped in runtime geometry');
    const e=sink(d.send({kind:'input',event:{kind:'pointer_down',source:'pointer',repeat:false,timestamp:d.now+1,id:1,x,y}as any}),'prechange pointer down');
    if(e.some(q=>q.kind==='render'))f=frame(e);
   }
   const change=(s:any)=>{const e=sink(d!.send({kind:'machine_snapshot',snapshot:s}),'profile changed');if(e.some(q=>q.kind==='read_content'))throw Error('auto route');f=frame(e)};
   if(scenario==='focused-remove')change(snap([A]));
   else if(scenario==='focused-profile-loss'){change(snap([A,B,C],'error',false));change(snap());}
   else if(scenario==='focused-disconnect'){change(snap([A,B,C],'ready',true,'disconnected'));change(snap());}
   else change(snap([A,C,B]));
   if(!f.nodes.some(n=>n.text?.includes('Spindle selection changed'))||f.nodes.some(n=>n.kind==='button'&&n.text==='Off'))throw Error('not closed after changed observation');
   if(scenario==='held-pointer-reorder')sink(d.send({kind:'input',event:{kind:'pointer_up',source:'pointer',repeat:false,timestamp:d.now+1,id:1,x,y}as any}),'stale pointer release');
   else sink(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}}),'stale focused activation');
   if(emitted.length)throw Error('stale action escaped to fake sink '+JSON.stringify(emitted));
  }
  records.push({width,height,shape,scenario,validFocusWasEnabled:focused.interaction.enabled,intercepted:emitted,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,scenario,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Pure synthetic WASM returned-effect interception, no MachineService or transport, never forward or execute a machine intent. Positive simulated Off proves fake sink nonvacuous; stale activation tests expected zero emitted requests.',before,stable,records,errors},null,2));if(errors.length||records.length!==36||!stable)process.exitCode=1;
