import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X382C-cloud-console-context-20261229/console-exact.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const marker='LOCAL DRAFT ONLY NOT A COMMAND';
for(const [width,height,shape] of sizes)for(const commit of [false,true])for(const scenario of ['new-session','permission-false','permission-unknown','disconnect-reconnect']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded; no transport');return e;};
  const key=()=>({source:'keyboard' as const,repeat:false,timestamp:d.now+1});
  const s=(session_id:number,connection_state:string,caps:any)=>({session_id,connection_state,machine_state:'Idle',timestamp:d.now+1000,status_observed_at:d.now+1000,capabilities:caps,axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'}} as any);
  passive(d.send({kind:'machine_snapshot',snapshot:s(1,'connected',{console:true})}));
  const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'console.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No console');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const edit=f.nodes.find(n=>n.id==='console_text');if(!edit||!edit.interaction.enabled)throw Error('Fixture editor unavailable');
  const update=(effects:any[])=>{passive(effects);if(effects.some(e=>e.kind==='render'))f=frame(effects)};
  update(d.send({kind:'input',event:{kind:'focus',node_id:'console_text',...key()}}));
  if(f.focus_id!=='console_text')throw Error('Editor not focused');
  update(d.send({kind:'input',event:{kind:'text',text:marker,edit_mode:'replace',...key()}}));
  if(commit){update(d.send({kind:'input',event:{kind:'key',key:'Enter',pressed:true,modifiers:[],...key()}}));}
  const summary=()=>({focus:f.focus_id,edit:f.nodes.find(n=>n.id==='console_text')?.value??null,review:f.nodes.find(n=>n.id==='review_line')?.text??null,send:f.nodes.filter(n=>n.kind==='button'&&n.text?.toLowerCase().startsWith('send')).map(n=>({text:n.text,enabled:n.interaction.enabled})),warnings:f.nodes.filter(n=>n.kind==='text'&&n.text?.includes('draft cleared')).map(n=>n.text),markerPresent:f.nodes.some(n=>n.text===marker||n.value===marker),buttons:f.nodes.filter(n=>n.kind==='button').map(n=>n.text)});
  const initial=summary(); if(!initial.markerPresent||commit&&initial.review!==marker)throw Error('Draft not established');
  const change=(a:any)=>update(d.send({kind:'machine_snapshot',snapshot:a}));
  if(scenario==='new-session')change(s(2,'connected',{console:true}));
  if(scenario==='permission-false')change(s(1,'connected',{console:false}));
  if(scenario==='permission-unknown')change(s(1,'connected',{}));
  if(scenario==='disconnect-reconnect')change(s(1,'disconnected',{console:true}));
  const afterChange=summary();change(s(scenario==='new-session'?2:1,'connected',{console:true}));const afterRestore=summary();
  records.push({width,height,shape,committed:commit,scenario,initial,afterChange,afterRestore,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,committed:commit,scenario,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Actual isolated native WASM unsent editor/commit review and context changes only (astra-382-2/3); fake text is not a command; never Send, no adapter.',before,stable,records,errors},null,2));if(errors.length||records.length!==48||!stable)process.exitCode=1;
