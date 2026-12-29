import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,screen} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X434S-cloud-step-preferences-20261229/preferences.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const; const values=['0.01','0.1','1','10'];
for(const [width,height,shape] of sizes)for(const initial of ['default','custom']){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write','sound','feedback'].includes(x.kind)))throw Error('Unexpected external effect (discarded) '+JSON.stringify(e.map(x=>x.kind)));return e;};const key=()=>({source:'button' as const,repeat:false,timestamp:d.now+1});
  passive(d.load(screen('fixture',[{id:'audit',kind:'text',text:'',bindings:{text:'text(session.jog_step ?? "missing")'}}],initial==='custom'?{session_defaults:{jog_step:0.025}}:{})));
  const open=()=>{const q=passive(d.send({kind:'navigate',target:'preferences.yaml',mode:'push'})).find(e=>e.kind==='read_content');if(!q)throw Error('No actual preferences route');return frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));};
  let f=open();
  const summary=()=>({options:f.nodes.filter(n=>n.kind==='button'&&values.includes(n.text??'')).map(n=>({id:n.id,text:n.text,a11y:n.a11y,style:n.style,enabled:n.interaction.enabled,value:n.value})),texts:f.nodes.filter(n=>n.kind==='text').map(n=>({id:n.id,text:n.text})),segment:f.nodes.find(n=>n.id==='preset_distance')??null});
  const starting=summary(); const after:any[]=[];
  for(const target of values){
   const opt=f.nodes.find(n=>n.kind==='button'&&n.text===target);if(!opt)throw Error('Exact choice not visible '+target+' '+JSON.stringify(summary().options));
   const e=passive(d.send({kind:'input',event:{kind:'focus',node_id:opt.id,...key()}}));if(e.some(x=>x.kind==='render'))f=frame(e);if(f.focus_id!==opt.id)throw Error('Focus mismatch '+target);
   const result=passive(d.send({kind:'input',event:{kind:'activate',...key()}}));if(result.some(x=>x.kind==='render'))f=frame(result);after.push({target,summary:summary()});
  }
  const back=frame(passive(d.send({kind:'input',event:{kind:'back',...key()}})));const sessionRead=back.nodes.find(n=>n.id==='audit')?.text;
  f=open();records.push({width,height,shape,initial,starting,after,sessionRead,reopened:summary(),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,initial,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-434-1 exact local session step choice behavior only; synthetic caller establishes custom/default state, actual preferences screen; no motion, hardware, or tone activation.',before,stable,records,errors},null,2));if(errors.length||records.length!==12||!stable)process.exitCode=1;
