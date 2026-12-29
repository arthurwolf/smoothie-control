import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X003U-cloud-demo-display-unknown-20261229';
const paths=[dir+'/display-settings.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const n=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'display-settings.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 const initial=passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()}));
 for(const [mode,settings] of [['initial',null],['unavailable',{available:false,display:{timeout_s:0}}],['omitted-after-false',{display:{timeout_s:0}}],['available',{available:true,display:{timeout_s:0}}],['unavailable-again',{available:false,display:{timeout_s:0}}],['null-after-false',{available:null,display:{timeout_s:0}}]] as const){
 const f=frame(mode==='initial'?initial:passive(d.send({kind:'host_root_changed',root:'settings',value:settings as any})));
 const note=f.nodes.find(n=>n.id==='display_card_note.message')?.text;
 const close=f.nodes.some(n=>n.id==='display_card_note.close');
 const timeout=f.nodes.find(n=>n.id==='timeout_summary')?.text;
 const editing=f.nodes.find(n=>n.id==='reduce_display_motion.hit')?.interaction?.enabled;
 records.push({width,height,shape,mode,note,close,timeout,editing,externalForwarded:0});
 if((note==='Settings storage unavailable. Changes last until restart.')!==mode.startsWith('unavailable')||close||timeout!=='Screen stays on'||!editing)errors.push({width,height,shape,mode,note,close,timeout,editing});
 }
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-3-1 unknown-storage transition only; prior explicit true/false tests exist. Synthetic host snapshots, no action, settings write, restart or physical effect.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==36)process.exitCode=1;
