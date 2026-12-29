import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,screen,encode} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url);
const src='examples/interface-sets/universal-small/override-overview.yaml', candidate='docs/research/shift-notes-iris-20261224/X430-override-reported-unit-candidate.yaml';
const paths=[src,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];


const obs=(value:number|null,validity='known',unit='percent')=>({value,validity,unit,observed_at:999});
for(const target of ['feed','flow','speed'] as const){
const modes=[
 ['valid',obs(87.125),'87.125%','87.125%'],
 ['zero',obs(0),'0%',target==='feed'?'0%':'No reading'],
 ['wrong-unit',obs(50,'known','mm'),'50%','No reading'],
 ['negative',obs(-1),'-1%','No reading'],
 ['maximum',obs(target==='feed'?10000:1000),target==='feed'?'10000%':'1000%',target==='feed'?'10000%':'1000%'],
 ['above',obs(target==='feed'?10001:1001),target==='feed'?'10001%':'1001%','No reading'],
 ['stale',obs(50,'stale','mm'),'Stale','Stale'],
 ['missing',undefined,'No reading','No reading'],
] as const;
for(const [width,height,shape] of [[800,480,'rect'],[360,360,'round'],[300,300,'rect'],[256,144,'rect'],[240,240,'round'],[480,220,'rect'],[640,172,'rect']] as const)
for(const [mode,reading,oldText,newText] of modes){
 let controls:any;
 for(const ver of ['before','candidate']){
  let d:Driver|undefined;
  try{
   d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
   const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
   safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:999,capabilities:{override:true,['override.'+target]:true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},overrides:{[target]:reading},interface_profile:{status:'ready',source:'/sd/config',printer:target==='flow',extruder:target==='flow',laser:target==='speed',cnc:target==='feed',plotter:false,lathe:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:'',bed_output:'',fan_output:'',spindle_output:'',hotend_unit:'',bed_unit:'',fan_unit:'',spindle_unit:'',tool_count:1,unmapped_count:0}} as any}));
   const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'caller.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No caller');
   const caller=screen('caller',[{kind:'button',id:'open',text:'Open',events:{activate:[{kind:'navigate',mode:'push',target:'override-overview.yaml',arguments:{override:target}}]}}]);
   safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:encode(JSON.stringify(caller))}));
   safe(d.send({kind:'input',event:{kind:'focus',source:'button',node_id:'open',repeat:false,timestamp:d.now+1}}));
   const req=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+2}})).find(e=>e.kind==='read_content');
   if(!req)throw Error('No navigation');
   const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(new URL(ver==='before'?src:candidate,root)).bytes()})));
   const bs=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label,enabled:n.interaction.enabled}));
   if(ver==='before')controls=bs;else if(JSON.stringify(bs)!==JSON.stringify(controls))throw Error('Action identity or guard changed');
   const wanted=ver==='before'?oldText:newText;
   const actual=f.nodes.find(n=>n.id==='n9.value');
   if(actual?.text!==wanted)throw Error(JSON.stringify({target,mode,ver,wanted,actual:actual?.text,nodes:f.nodes.filter(n=>n.text).map(n=>[n.id,n.text])}));
   records.push({target,width,height,shape,mode,ver,wanted,actual:actual.text,geometry:{bounds:actual.bounds,clip:actual.clip},buttons:bs,external:0});
  }catch(e){errors.push({target,width,height,shape,mode,ver,error:String(e)});}finally{d?.runtime.dispose();}
 }
}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Actual isolated native passive override reported-value guard; navigation synthetic caller only, no control actuation/device.',before,stable,records,errors},null,2));
if(!stable||errors.length||records.length!==336)process.exitCode=1;
