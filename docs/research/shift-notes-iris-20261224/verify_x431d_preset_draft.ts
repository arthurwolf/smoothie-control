import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,screen,encode} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url), records=[], errors=[];
const p='docs/research/shift-notes-iris-20261224/X431D-cloud-draft-20261229/';
const paths=[p+'presets-exact.yaml',p+'adjust-exact.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async x=>[x,createHash('sha256').update(await Bun.file(new URL(x,root)).bytes()).digest('hex')])))}
const before=await hashes();
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 let d:Driver|undefined;
 try{
 d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const caller=screen('caller',['feed','flow','speed'].map(target=>({kind:'button',id:'open-'+target,text:target,events:{activate:[{kind:'navigate',mode:'push',target:'override-presets.yaml',arguments:{override:target}}]}})));
 const sources:Record<string,Uint8Array>={'caller.yaml':encode(JSON.stringify(caller)),'override-presets.yaml':await Bun.file(new URL(paths[0],root)).bytes(),'override-adjust.yaml':await Bun.file(new URL(paths[1],root)).bytes()};
 const settle=(es:any[])=>{const q=es.find(e=>e.kind==='read_content');if(q){if(!sources[q.path])throw Error('unexpected route '+q.path);es=safe(d!.send({kind:'content_loaded',key:q.key,path:q.path,bytes:sources[q.path]}));}return frame(es)};
 let ts=1000; const update=(target:string,status='ready')=>safe(d!.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:++ts,status_observed_at:ts,capabilities:{override:true,'override.feed':true,'override.flow':true,'override.speed':true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status,printer:target==='flow',extruder:target==='flow',laser:target==='speed',cnc:target==='feed'}} as any}));
 update('feed');
 let f=settle(safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'caller.yaml'})));
 const click=(n:any)=>{if(!n||!n.interaction.enabled)throw Error('target absent or disabled');const e=safe(d!.send({kind:'input',event:{kind:'focus',node_id:n.id,source:'button',repeat:false,timestamp:d!.now+1}}));if(e.some(x=>x.kind==='render'))f=frame(e);if(!f.nodes.some(x=>x.id===n.id&&x.interaction.focused))throw Error('not focused '+n.id);return settle(safe(d!.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d!.now+1}})))};
 const title=(s:string)=>f.nodes.some(n=>n.text===s);
 const pick=(s:string)=>{const ns=f.nodes.filter(n=>n.kind==='button'&&n.text===s&&n.interaction.enabled);if(ns.length!==1)throw Error('expected unique button '+s+' got '+ns.length+'; '+f.nodes.filter(n=>n.text).map(n=>n.text));return ns[0]};
 const draft=()=>f.nodes.find(n=>['n37.value','n39.value'].includes(n.id))?.text;
 const expected:Record<string,string>={feed:'110%',flow:'75%',speed:'25%'};
 const targets=['feed','flow','speed'] as const;
 const expect=(p:boolean,msg:string)=>{if(!p)throw Error(msg+'; '+f.nodes.filter(n=>n.text).map(n=>n.id+':'+n.text).join('|'))};
 const enter=(target:string)=>{const e=update(target);if(e.some(x=>x.kind==='render'))f=frame(e);f=click(pick(target));};
 const back=()=>{f=click(pick('Back'));};
 for(const t of targets){
  enter(t); expect(draft()==='Choose a preset','initial draft false');
  f=click(pick('Edit percent')); expect(title('Start at 100%'),'unselected review target'); back();expect(draft()==='Choose a preset','unselected review mutated draft');
  f=click(pick(expected[t]));expect(draft()===expected[t],'selected draft wrong');
  f=click(pick('Review draft'));expect(title('Draft %'),'selected review fallback');
  const input=f.nodes.find(n=>n.id==='operator_'+t+'_percent');expect(Boolean(input),'wrong review target');
  back();expect(draft()===expected[t],'Back lost draft');back();
  records.push({width,height,shape,target:t,initial:'Choose a preset',selected:expected[t],reviewTarget:input!.id,backRetained:true,external:0});
 }
 for(const t of targets){enter(t);expect(draft()===expected[t],'cross-channel draft contamination');back();}
 // Unsupported flow/speed profile: no draft controls; after exact profile recovery, prior channel draft retained.
 for(const t of ['flow','speed']){enter(t);const e=update('feed');f=frame(e);expect(!draft()&&!f.nodes.some(n=>n.text==='Review draft'),'lost profile shows draft controls');const r=update(t);f=frame(r);expect(draft()===expected[t],'profile recovery lost independent draft');back();}
 records.push({width,height,shape,crossChannelRetained:true,profileLossRecovery:true,external:0});
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d?.runtime.dispose();}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Actual isolated passive original astra-431-2 behavioral review, local draft state and navigation only, never commit or machine action; no visual qualification.',before,stable,records,errors},null,2));if(errors.length||records.length!==24||!stable)process.exitCode=1;
