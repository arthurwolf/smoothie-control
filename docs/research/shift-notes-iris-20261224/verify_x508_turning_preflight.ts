import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),records=[],errors=[];
const current='examples/interface-sets/universal/turning-preflight.yaml',candidate='docs/research/shift-notes-iris-20261224/X508-turning-preflight-status-candidate.yaml';
for(const [width,height,shape] of [[800,480,'rect'],[480,220,'rect'],[256,144,'rect'],[640,172,'rect'],[240,240,'round'],[360,360,'round']] as const)for(const mode of ['unknown','loading','error','ready-lathe','ready-other'])for(const version of ['before','candidate']){
 let d:Driver|undefined;try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{'query.machine_config':true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:mode.startsWith('ready')?'ready':mode,lathe:mode!=='ready-other',cnc:mode==='ready-other'}};
 safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));
 const load=async(q:any,p:string)=>safe(d!.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(p,root)).bytes()}));
 const caller={schema_version:'0.1',id:'x508-entry',root:{id:'root',kind:'container',children:[{id:'open',kind:'button',text:'Open turning preparation',events:{activate:[{kind:'navigate',target:'turning-preflight.yaml',mode:'push'}]}}]}};
 const q=safe(d.send({kind:'start',interface_id:'universal',entry_screen:'x508-entry.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No caller');
 let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:new TextEncoder().encode(JSON.stringify(caller))})));
 const press=(node:any)=>{if(!node?.interaction.enabled)throw Error('Missing enabled local route');const g=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:node.id,source:'button',repeat:false,timestamp:d!.now+1}})));if(g.focus_id!==node.id)throw Error('Focus mismatch '+node.id);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}}))};
 const open=press(f.nodes.find(n=>n.id==='open')).find(e=>e.kind==='read_content');if(open?.path!=='turning-preflight.yaml')throw Error('Wrong preparation route');
 f=frame(await load(open,version==='before'?current:candidate));const initial=f.screen_instance_id;
 const check=(view:any,ready:boolean,lathe:boolean)=>{if(view.nodes.some(n=>n.text==='Turning setup')!==lathe)throw Error('False lathe classification');if(view.nodes.some(n=>n.id==='prepare-detect')===ready)throw Error('Detect visibility');for(const names of [['Tool selection'],['Select work system','Work system'],['Choose file']])if(!view.nodes.some(n=>names.includes(n.text??'')))throw Error('Missing original route '+names.join('/'));};
 if(mode==='ready-other'){if(f.nodes.some(n=>n.text==='Turning setup')||!f.nodes.some(n=>n.id==='capability_text'))throw Error('Requires-lathe fallback missing');records.push({width,height,shape,mode,version,entryGuard:true,external:0});continue}
 check(f,mode.startsWith('ready'),true);
 if(!mode.startsWith('ready')){
  const expected=version==='before'?'Machine type not detected':mode==='error'?'Cannot read configuration':mode==='loading'?'Reading configuration…':'Machine type not detected';if(!f.nodes.some(n=>n.text===expected))throw Error('Wrong status '+expected);
  const action=f.nodes.find(n=>n.id==='prepare-detect');const effects=press(action);let req=effects.find(e=>e.kind==='read_content');if(req?.path!=='discovery.yaml')throw Error('Wrong existing Detect route');let loaded=await load(req,'examples/interface-sets/universal/discovery.yaml');const alias=loaded.find(e=>e.kind==='read_content');if(alias){if(alias.path!=='shared/machine-v1/connection/discovery.yaml')throw Error('Incorrect alias destination');loaded=await load(alias,'examples/shared-screens/machine-v1/connection/discovery.yaml')}
  f=frame(loaded);const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');const ret=press(back);const rr=ret.find(e=>e.kind==='read_content');if(rr){if(rr.path!=='turning-preflight.yaml')throw Error('Wrong Back');f=frame(await load(rr,version==='before'?current:candidate));}else f=frame(ret);if(f.screen_instance_id!==initial)throw Error('Back identity changed');check(f,false,true);
  const changed=safe(d.send({kind:'machine_snapshot',snapshot:{...snap,timestamp:1001,interface_profile:{status:'ready',cnc:true,lathe:false}} as any}));if(changed.some(e=>e.kind==='read_content'))throw Error('Unexpected auto-navigation');f=frame(changed);if(f.nodes.some(n=>n.text==='Turning setup'))throw Error('Turning route survives lost lathe guard');
 }
 records.push({width,height,shape,mode,version,external:0});
 }catch(e){errors.push({width,height,shape,mode,version,error:String(e)})}finally{d?.runtime.dispose()}
}
console.log(JSON.stringify({scope:'Actual turning preparation and discovery local routes/Back, passive synthetic profile transition; no detect query or machine action.',records,errors},null,2));if(errors.length||records.length!==60)process.exitCode=1;
