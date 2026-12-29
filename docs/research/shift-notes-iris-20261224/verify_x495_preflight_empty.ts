import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),records=[],errors=[];
const src='examples/interface-sets/universal/preflight-center.yaml',candidate='docs/research/shift-notes-iris-20261224/X495-preflight-empty-candidate.yaml';
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)
for(const from of ['prepare','workspace-guide'])for(const mode of ['empty','absent'])for(const version of ['current','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',...(mode==='absent'?{}:{cnc:false,printer:false,laser:false,plotter:false,lathe:false})}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const load=async(e:any,p:string)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(p,root)).bytes()})));
const entry=from+'.yaml',caller='examples/interface-sets/universal/'+entry;
const q=safe(d.send({kind:'start',interface_id:'universal',entry_screen:entry})).find(e=>e.kind==='read_content');if(!q)throw Error('No actual caller');
let f=await load(q,caller);
const original=f.screen_instance_id;
const press=(n:any)=>{const ff=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(ff.focus_id!==n.id)throw Error('Focus mismatch '+n.id);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}));};
function ops(x:any){return x.nodes.filter(n=>n.kind==='button'&&/^(Print|Milling|Laser|Drawing|Turning) (preparation|setup)$/.test(n.text??'')).map(n=>n.text);}
function empty(x:any){const tools=x.nodes.filter(n=>n.kind==='button'&&n.text==='Available tools');if(tools.length!==1||!x.nodes.some(n=>n.kind==='text'&&['No operations reported','No operations reported.'].includes(n.text??''))||ops(x).length)throw Error('Missing/excess ready-zero controls');return tools[0];}
for(let visit=0;visit<2;visit++){
 const lib=f.nodes.find(n=>n.kind==='button'&&((from==='prepare'&&['Preparation library','Prep library'].includes(n.text??''))||(from==='workspace-guide'&&['Prepare','Preparation library'].includes(n.text??''))));
 if(!lib)throw Error('Actual caller entry not found '+JSON.stringify(f.nodes.filter(n=>n.kind==='button').map(n=>n.text)));
 const req=press(lib).find(e=>e.kind==='read_content');if(!req||req.path!=='preflight-center.yaml')throw Error('Wrong caller route '+req?.path);
 f=await load(req,version==='current'?src:candidate);const instance=f.screen_instance_id;let tool=empty(f);
 const e=press(tool).find(e=>e.kind==='read_content');if(!e||e.path!=='shared/machine-v1/extensions.yaml')throw Error('Wrong Tools route');
 f=await load(e,'examples/shared-screens/machine-v1/extensions.yaml');const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!back)throw Error('No Tools Back');
 let ret=press(back),rr=ret.find(e=>e.kind==='read_content');if(rr){if(rr.path!=='preflight-center.yaml')throw Error('Wrong return');f=await load(rr,version==='current'?src:candidate);}else f=frame(ret);
 if(f.screen_instance_id!==instance)throw Error('Wrong library return');empty(f);
 const single=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1001+visit*3,interface_profile:{status:'ready',cnc:true,printer:false,laser:false,plotter:false,lathe:false}} as any}));if(single.some(e=>e.kind==='read_content'))throw Error('Singleton bypass on passive change');f=frame(single);if(ops(f).length!==1||!ops(f)[0].startsWith('Milling')||f.nodes.some(n=>n.kind==='button'&&n.text==='Available tools'))throw Error('Wrong singleton');
 const restore=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1002+visit*3} as any}));if(restore.some(e=>e.kind==='read_content'))throw Error('Empty auto-followed');f=frame(restore);empty(f);
 const b2=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!b2)throw Error('No library Back');
 ret=press(b2);rr=ret.find(e=>e.kind==='read_content');if(rr){if(rr.path!==entry)throw Error('Wrong caller return '+rr.path);f=await load(rr,caller);}else f=frame(ret);
 if(f.screen_instance_id!==original)throw Error('Wrong actual caller instance');
}
records.push({width,height,shape,from,mode,version,visits:2,toolsBackAndCallerBack:true,passiveSingleton:true,external:0});
}catch(e){errors.push({width,height,shape,from,mode,version,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Actual Prepare machine and Workspace guide caller→preflight library→Tools→Back→caller, repeated twice; passive singleton transition and empty restore, no automatic follow or machine action.',records,errors},null,2));if(errors.length||records.length!==48)process.exitCode=1;
