import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X436R-cloud-prepare-routes-20261229/prepare.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const profiles=[['printer',['printer','extruder','heated_bed'],'ready',false],['cnc',['cnc','spindle'],'ready',false],['multi',['printer','cnc','laser','plotter','lathe','spindle','extruder','heated_bed'],'ready',true],['unknown',[],'unknown',false],['tool-only',[],'ready',true]] as const;
const map=new Map([['Detect machine','discovery.yaml'],['Print prep','print-preflight.yaml'],['Print preparation','print-preflight.yaml'],['Milling prep','milling-preflight.yaml'],['Milling preparation','milling-preflight.yaml'],['Laser prep','laser-preflight.yaml'],['Laser preparation','laser-preflight.yaml'],['Drawing prep','drawing-preflight.yaml'],['Drawing preparation','drawing-preflight.yaml'],['Turning prep','turning-preflight.yaml'],['Turning preparation','turning-preflight.yaml'],['Prep library','preflight-center.yaml'],['Preparation library','preflight-center.yaml'],['Reference axes','homing.yaml'],['Move axes','motion.yaml'],['Tool selection','tools.yaml'],['Temperature','temperature.yaml'],['Filament','filament.yaml'],['Bed setup','leveling.yaml'],['Bed / calibration','leveling.yaml'],['Work origin','work-offset.yaml']]);
for(const [width,height,shape] of sizes)for(const [profile,flags,status,tool] of profiles.filter(x=>!["unknown","tool-only"].includes(x[0]))){
 const includes=(k:string)=>(flags as readonly string[]).includes(k);
 const operations=['printer','cnc','laser','plotter','lathe'].filter(includes);
 const prep=status==='ready'&&operations.length===1?[({printer:'print',cnc:'milling',laser:'laser',plotter:'drawing',lathe:'turning'} as any)[operations[0]]+'-preflight.yaml']:['preflight-center.yaml'];
 const want=[...(status!=='ready'?['discovery.yaml']:[]),...prep,'homing.yaml','motion.yaml',...(tool||includes('spindle')?['tools.yaml']:[]),...(includes('extruder')||includes('heated_bed')?['temperature.yaml']:[]),...(includes('extruder')?['filament.yaml']:[]),...(includes('printer')?['leveling.yaml']:[]),'work-offset.yaml'];
 for(const target of want){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{tool},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status,source:'synthetic',devices:[],...Object.fromEntries(['printer','cnc','laser','plotter','lathe','spindle','extruder','heated_bed'].map(k=>[k,includes(k)]))}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'prepare.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const rows=f.nodes.filter(n=>n.kind==='button'&&map.has(n.text??''));const actual=rows.map(n=>map.get(n.text!));if(JSON.stringify(actual)!==JSON.stringify(want))throw Error('Route order/filter wrong '+JSON.stringify(actual));
  const pick=rows.find(n=>map.get(n.text!)===target);if(!pick)throw Error('Missing target');const e=passive(d.send({kind:'input',event:{kind:'focus',node_id:pick.id,...key()}}));if(e.some(x=>x.kind==='render'))f=frame(e);if(f.focus_id!==pick.id)throw Error('Focus missing');
  const next=passive(d.send({kind:'input',event:{kind:'activate',...key()}})).filter(e=>e.kind==='read_content');if(next.length!==1||next[0].path!==target)throw Error('Wrong route request');
  records.push({width,height,shape,profile,target,actual:next[0].path,routeSet:actual,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,profile,target,error:String(e)})}finally{d.runtime.dispose()}
 }
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-436-1 prepare profile navigation request only, no destination loaded, no actual homing or other commands; synthetic tool flag',before,stable,records,errors},null,2));if(errors.length||!stable)process.exitCode=1;
