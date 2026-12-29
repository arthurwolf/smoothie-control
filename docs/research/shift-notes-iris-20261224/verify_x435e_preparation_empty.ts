import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),dir='docs/research/shift-notes-iris-20261224/X435E-cloud-preparation-empty-20261229/',paths=[dir+'preflight-center.yaml',dir+'extensions.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),main=await Bun.file(new URL(paths[0],root)).bytes(),other=await Bun.file(new URL(paths[1],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const roles=['printer','cnc','laser','plotter','lathe'];const labels=['Print','Milling','Laser','Drawing','Turning'];
const cases=[{name:'missing',status:'absent',flags:[]},{name:'loading',status:'loading',flags:['printer']},{name:'error',status:'error',flags:['printer']},{name:'empty',status:'ready',flags:[]},...roles.map(k=>({name:k,status:'ready',flags:[k]})),{name:'mixed',status:'ready',flags:['printer','cnc','lathe']},{name:'all',status:'ready',flags:roles}];
for(const [width,height,shape] of sizes)for(const c of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  let t=3000;const snap=(status:string,flags:string[])=>({session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:++t,status_observed_at:t,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...(status==='absent'?{}:{interface_profile:{status,source:'synthetic',devices:[],...Object.fromEntries(roles.map(k=>[k,flags.includes(k)]))}})}as any);
  passive(d.send({kind:'machine_snapshot',snapshot:snap(c.status,c.flags)}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'preflight-center.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No initial screen');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:main})));
  const sum=()=>({roles:labels.filter(l=>f.nodes.some(n=>n.kind==='button'&&n.text?.startsWith(l+' '))),tools:f.nodes.filter(n=>n.kind==='button'&&n.text==='Available tools').map(n=>n.id),text:f.nodes.filter(n=>n.kind==='text').map(n=>n.text),exits:f.nodes.filter(n=>n.kind==='button'&&['Back','Home','Stop'].includes(n.text??'')).map(n=>n.text),focus:f.focus_id});
  const initial=sum();let toolsRoute:string|null=null,toolsFocusRestored:boolean|null=null;
  if(c.name==='empty'){
   if(initial.tools.length!==1)throw Error('No unique ready-empty tools fallback');
   const focus=passive(d.send({kind:'input',event:{kind:'focus',node_id:initial.tools[0]!,...key()}}));if(focus.some(e=>e.kind==='render'))f=frame(focus);if(f.focus_id!==initial.tools[0])throw Error('No Tools focus');
   const nav=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).find(e=>e.kind==='read_content');if(!nav||nav.path!=='extensions.yaml')throw Error('Wrong tools route');toolsRoute=nav.path;const loaded=frame(passive(d.send({kind:'content_loaded',key:nav.key,path:nav.path,bytes:other})));if(!loaded.nodes.length)throw Error('No tools frame');
   const back=passive(d.send({kind:'input',event:{kind:'back',...key()}}));f=frame(back);toolsFocusRestored=f.focus_id===initial.tools[0];
  }
  const e=passive(d.send({kind:'machine_snapshot',snapshot:snap('ready',['printer'])}));if(e.some(x=>x.kind==='read_content'))throw Error('Unexpected automatic preflight route');if(e.some(x=>x.kind==='render'))f=frame(e);
  records.push({width,height,shape,case:c.name,initial,afterChange:sum(),toolsRoute,toolsFocusRestored,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Actual isolated preparation library empty/profile visibility, Tools/back and no autoroute (astra-435-2); no command or device.',before,stable,records,errors},null,2));if(errors.length||records.length!==66||!stable)process.exitCode=1;
