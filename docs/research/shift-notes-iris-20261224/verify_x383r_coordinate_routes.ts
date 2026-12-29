import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),dir='docs/research/shift-notes-iris-20261224/X383R-cloud-coordinate-routes-20261229/',paths=[dir+'coordinate-center.yaml',dir+'jog-axis.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),main=await Bun.file(new URL(paths[0],root)).bytes(),jog=await Bun.file(new URL(paths[1],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const m={value:2,unit:'mm',validity:'known',observed_at:1000};const cases=[{name:'legacy-x',axes:{x:m},flags:['cnc'],x:true},{name:'lathe-x',axes:{x:m},flags:['lathe'],x:true},{name:'mixed-x',axes:{x:m},flags:['lathe','cnc'],x:true},{name:'mapped-x',axes:{lift:m},configured_axes:{X:'lift'},flags:['cnc'],x:true},{name:'mapped-no-reading',axes:{z:m},configured_axes:{X:'lift',Z:'z'},flags:['cnc'],x:false},{name:'no-x',axes:{z:m},flags:['cnc'],x:false}];
const destinations=[['Reference axes','homing.yaml'],['Axis positions','axis-info.yaml'],['Select work system','work-offset.yaml'],['Home Z offset','z-offset.yaml'],['Jog X','jog-axis.yaml']];
for(const [width,height,shape] of sizes)for(const c of cases)for(const [label,expected] of destinations.filter(x=>c.x||x[1]!=='jog-axis.yaml')){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{jog:false},axes:c.axes,...('configured_axes' in c?{configured_axes:c.configured_axes}:{}),outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],...Object.fromEntries(['printer','cnc','laser','plotter','lathe'].map(k=>[k,c.flags.includes(k)]))}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'coordinate-center.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No coordinate center');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:main})));
  const labels=f.nodes.filter(n=>n.kind==='button').map(n=>n.text);const xRow=f.nodes.find(n=>n.kind==='button'&&['Jog X','X · Radial'].includes(n.text??''));if(Boolean(xRow)!==c.x)throw Error('Unexpected X link');
  const target=f.nodes.find(n=>n.kind==='button'&&(n.text===label||label==='Select work system'&&n.text==='Work system'||label==='Jog X'&&n.text==='X · Radial'));if(!target)throw Error('Missing target '+label+' '+JSON.stringify(labels));
  const e=passive(d.send({kind:'input',event:{kind:'focus',node_id:target.id,...key()}}));if(e.some(x=>x.kind==='render'))f=frame(e);if(f.focus_id!==target.id)throw Error('Target focus mismatch');
  const nav=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(nav.length!==1||nav[0].path!==expected)throw Error('Wrong route '+JSON.stringify(nav.map(n=>n.path)));
  let jogFrameTexts:string[]|null=null,backFocusRestored:boolean|null=null;
  if(expected==='jog-axis.yaml'){
   const actual=frame(passive(d.send({kind:'content_loaded',key:nav[0].key,path:nav[0].path,bytes:jog})));jogFrameTexts=actual.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>n.text!);
   const back=frame(passive(d.send({kind:'input',event:{kind:'back',...key()}})));backFocusRestored=back.focus_id===target.id;
  }
  records.push({width,height,shape,case:c.name,expected,actual:nav[0].path,xRow:xRow?.text??null,initialButtons:labels,jogFrameTexts,backFocusRestored,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,expected,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-383-1 coordinate center visibility and typed navigation; exact jog target and Back, other target request paths only. No jog/control action or real machine.',before,stable,records,errors},null,2));if(errors.length||records.length!==168||!stable)process.exitCode=1;
