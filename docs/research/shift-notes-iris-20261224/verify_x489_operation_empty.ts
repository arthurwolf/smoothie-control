import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),records=[],errors=[];
const src='examples/interface-sets/universal/operation-center.yaml',candidate='docs/research/shift-notes-iris-20261224/X489-operation-empty-candidate.yaml';
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)
for(const mode of ['empty','absent','loading','error','single','multi'])for(const version of ['current','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:mode==='loading'?'loading':mode==='error'?'error':'ready',...(mode==='absent'?{}:{cnc:mode==='single'||mode==='multi',printer:mode==='multi',laser:false,plotter:false,lathe:false})}};
safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
const caller={schema_version:'0.1',id:'x489-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Tasks',events:{activate:[{kind:'navigate',target:'operation-center.yaml',mode:'push'}]}}]}};
const q=safe(d.send({kind:'start',interface_id:'universal',entry_screen:'x489-entry.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No caller');
let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
const press=(n:any)=>{const ff=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(ff.focus_id!==n.id)throw Error('Focus mismatch');return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}));};
const open=press(f.nodes.find(n=>n.id==='open')).find(e=>e.kind==='read_content');if(!open||open.path!=='operation-center.yaml')throw Error('Wrong operation library');
const load=async(e:any,p:string)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(p,root)).bytes()})));
f=await load(open,version==='current'?src:candidate);
const instance=f.screen_instance_id;
const check=(x:any,m:string)=>{
 const action=x.nodes.filter(n=>n.kind==='button'&&n.text==='Available tools');
 const expected=m==='empty'||m==='absent';if(action.length!==(expected?1:0))throw Error('Fallback action gate');
 if(expected&&!x.nodes.some(n=>n.kind==='text'&&['No operations reported','No operations reported.'].includes(n.text??'')))throw Error('Missing empty reason');
 const operations=x.nodes.filter(n=>n.kind==='button'&&['Printing','Milling / routing','Laser','Plotting','Turning'].includes(n.text)).map(n=>n.text).sort();
 const want=m==='single'?['Milling / routing']:m==='multi'?['Milling / routing','Printing']:[];
 if(JSON.stringify(operations)!==JSON.stringify(want))throw Error('Unexpected operations '+JSON.stringify(operations));
 return action[0];
};
const action=check(f,mode); let route=null;
if(action){
 let e:any[];
 if(mode==='empty'){const b=action.bounds;const px=b.x+b.width/2,py=b.y+b.height/2;safe(d.send({kind:'input',event:{kind:'pointer_down',source:'pointer',id:1,x:px,y:py,repeat:false,timestamp:d.now+1}}));e=safe(d.send({kind:'input',event:{kind:'pointer_up',source:'pointer',id:1,x:px,y:py,repeat:false,timestamp:d.now+1}}));}
 else e=press(action);
 const req=e.find(e=>e.kind==='read_content');if(!req||req.path!=='shared/machine-v1/extensions.yaml')throw Error('Incorrect explicit route '+req?.path);
 f=await load(req,'examples/shared-screens/machine-v1/extensions.yaml');const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!back)throw Error('Missing Tools Back');
 const effects=press(back),rr=effects.find(e=>e.kind==='read_content');if(rr){if(rr.path!=='operation-center.yaml')throw Error('Wrong return');f=await load(rr,version==='current'?src:candidate);}else f=frame(effects);
 if(f.screen_instance_id!==instance)throw Error('Wrong back-stack instance');check(f,mode);route={kind:mode==='empty'?'touch':'Select',target:req.path,returned:true};
}
const change=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1001,interface_profile:{status:'ready',cnc:true,printer:false,laser:false,plotter:false,lathe:false}} as any}));
if(change.some(e=>e.kind==='read_content'))throw Error('Singleton bypass triggered on passive change');f=frame(change);if(f.screen_instance_id!==instance)throw Error('Context changed');check(f,'single');
const empty=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1002,interface_profile:{status:'ready',cnc:false,printer:false,laser:false,plotter:false,lathe:false}} as any}));if(empty.some(e=>e.kind==='read_content'))throw Error('Fallback auto-followed');f=frame(empty);check(f,'empty');
records.push({width,height,shape,mode,version,route,passiveSingleton:true,passiveEmpty:true,external:0});
}catch(e){errors.push({width,height,shape,mode,version,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Actual universal operation library ready-zero, absent flags, loading/error and populated states; explicit Tools touch/Select, real Back and passive profile transitions. No automatic follow or machine action.',records,errors},null,2));if(errors.length||records.length!==72)process.exitCode=1;
