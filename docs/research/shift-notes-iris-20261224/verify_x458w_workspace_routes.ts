import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),dir='docs/research/shift-notes-iris-20261224/X458W-cloud-workspace-routes-20261229/',targets=['workspace-guide.yaml','print-preflight.yaml','milling-preflight.yaml','laser-preflight.yaml','drawing-preflight.yaml','turning-preflight.yaml','preflight-center.yaml'];
const paths=[...targets.map(x=>dir+x),'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),source=new Map(await Promise.all(targets.map(async p=>[p,await Bun.file(new URL(dir+p,root)).bytes()]))),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const profiles=[['printer',['printer'],'ready','print-preflight.yaml'],['cnc',['cnc'],'ready','milling-preflight.yaml'],['laser',['laser'],'ready','laser-preflight.yaml'],['plotter',['plotter'],'ready','drawing-preflight.yaml'],['lathe',['lathe'],'ready','turning-preflight.yaml'],['mixed',['printer','laser'],'ready','preflight-center.yaml'],['none',[],'ready','preflight-center.yaml'],['loading',['printer'],'loading','preflight-center.yaml'],['absent',[],'absent','preflight-center.yaml']] as const;
for(const [width,height,shape] of sizes)for(const [name,flags,status,target] of profiles){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};
  const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  let t=3000;const snapshot=(flags:readonly string[],status:string)=>({session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:++t,status_observed_at:t,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...(status==='absent'?{}:{interface_profile:{status,source:'synthetic',devices:[],...Object.fromEntries(['printer','cnc','laser','plotter','lathe'].map(k=>[k,flags.includes(k)]))}})}as any);
  passive(d.send({kind:'machine_snapshot',snapshot:snapshot(flags,status)}));
  const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'workspace-guide.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No workspace guide request');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:source.get('workspace-guide.yaml')!})));
  const prep=()=>f.nodes.filter(n=>n.kind==='button'&&['Prepare','Preparation library'].includes(n.text??''));
  if(prep().length!==1)throw Error('Expected exactly one preparation row; got '+JSON.stringify(f.nodes.filter(n=>n.kind==='button').map(n=>[n.id,n.text])));
  const pick=prep()[0]!;
  const next=passive(d.send({kind:'input',event:{kind:'focus',node_id:pick.id,...key()}}));if(next.some(x=>x.kind==='render'))f=frame(next);if(f.focus_id!==pick.id)throw Error('Preparation focus missing');
  const nav=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(nav.length!==1||nav[0].path!==target)throw Error('Wrong target '+JSON.stringify(nav.map(n=>n.path)));
  const entered=frame(passive(d.send({kind:'content_loaded',key:nav[0].key,path:nav[0].path,bytes:source.get(target)!})));if(!entered.nodes.length)throw Error('No actual target frame');
  const r=passive(d.send({kind:'input',event:{kind:'back',...key()}}));if(r.some(x=>x.kind==='read_content'))throw Error('Unexpected extra route after Back');f=frame(r);
  if(prep().length!==1)throw Error('Back not guide');const restoredFocus=f.focus_id;
  const jobs=f.nodes.find(n=>n.kind==='button'&&['Jobs','Job workflow'].includes(n.text??''));if(!jobs)throw Error('No Jobs');
  const e=passive(d.send({kind:'input',event:{kind:'focus',node_id:jobs.id,...key()}}));if(e.some(x=>x.kind==='render'))f=frame(e);if(f.focus_id!==jobs.id)throw Error('Jobs focus missing');
  const changed=passive(d.send({kind:'machine_snapshot',snapshot:snapshot(flags.includes('printer')?['cnc']:['printer'],'ready')}));if(changed.some(x=>x.kind==='read_content'))throw Error('Profile auto navigation');if(changed.some(x=>x.kind==='render'))f=frame(changed);
  records.push({width,height,shape,profile:name,expected:target,actual:nav[0].path,targetFrameNodes:entered.nodes.length,backFocusRestored:restoredFocus===pick.id,unrelatedFocusRetained:f.focus_id===jobs.id,afterChangeOnePrep:prep().length===1,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,profile:name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-458-1/2 workspace preparation route selection and Back only; exact six destination source frames, no output or controller command.',before,stable,records,errors},null,2));if(errors.length||records.length!==54||!stable)process.exitCode=1;
