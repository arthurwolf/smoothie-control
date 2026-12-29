import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url);
const paths=['docs/research/shift-notes-iris-20261224/X388F-cloud-frame-list-20261229/coordinate-systems-wide-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(), bytes=await Bun.file(new URL(paths[0],root)).bytes();
const records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const labels=['G54','G55','G56','G57','G58','G59','G59.1','G59.2','G59.3'];
const cases=[...labels.map((x,i)=>({case:x,value:i+1,validity:'known',expected:x})),{case:'stale',value:3,validity:'stale',expected:null},{case:'unknown',value:5,validity:'unknown',expected:null},{case:'fractional',value:2.5,validity:'known',expected:null},{case:'out-of-range',value:10,validity:'known',expected:null},{case:'absent',value:null,validity:null,expected:null}];
for(const [width,height,shape] of sizes){
 let d:Driver|undefined;
 try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
  const passive=(effects:any[])=>{if(effects.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('Unexpected external effect (dropped)');return effects;};
  let t=1000;
  const snap=(c:any)=>({session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:++t,status_observed_at:t,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...(c.value===null?{}:{work_offset:{validity:c.validity,value:c.value}})} as any);
  passive(d.send({kind:'machine_snapshot',snapshot:snap(cases[0])}));
  const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'coordinate-systems.yaml'})).find(e=>e.kind==='read_content');
  if(!q)throw Error('No screen load');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const pick=f.nodes.find(n=>n.kind==='button'&&n.text?.startsWith('G54'));if(!pick)throw Error('No G54');
  const focused=passive(d.send({kind:'input',event:{kind:'focus',node_id:pick.id,source:'button',repeat:false,timestamp:d.now+1}}));
  if(focused.some(x=>x.kind==='render'))f=frame(focused);
  const focus=f.focus_id;if(focus!==pick.id)throw Error('Initial focus not visible');
  for(const c of cases){
   const e=passive(d.send({kind:'machine_snapshot',snapshot:snap(c)}));if(e.some(x=>x.kind==='read_content'))throw Error('Auto-navigation');
   if(e.some(x=>x.kind==='render'))f=frame(e);
   const suffix=f.nodes.filter(n=>n.kind==='button'&&n.text?.includes(' · active')).map(n=>n.text?.replace(' · active',''));
   const header=f.nodes.filter(n=>n.kind==='text').map(n=>({id:n.id,text:n.text,bounds:n.bounds,clip:n.clip}));
   records.push({width,height,shape,case:c.case,expected:c.expected,active:suffix,focusRetained:f.focus_id===focus,header,explicitActiveHeader:header.some(n=>n.text?.includes('Active:')),observedNoNav:true,externalForwarded:0});
  }
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d?.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Actual native WASM pure passive observation list; no commands, no outputs; original astra-388-3 only; no visual claim.',before,stable,records,errors},null,2));if(errors.length||records.length!==84||!stable)process.exitCode=1;
