import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X042G-cloud-wrap-grid-traversal-20261229';
const paths=[dir+'/macro-grid.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const bytes=await Bun.file(paths[0]).bytes();
const decoder=new TextDecoder(), enc=new TextEncoder();
const record=(f:any,id:string)=>{const n=f.nodes.find((x:any)=>x.id===id);return {focus:f.focus_id??null,id,exists:!!n,clip:n?.clip??null,bounds:n?.bounds??null,whole:!!n&&n.bounds.width>0&&n.bounds.height>0&&n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height}};
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const show of [true,false])for(const input of ['button','touch'] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const req=safe(d.send({kind:'start',interface_id:'macro-grid-example',entry_screen:'macro-grid.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 let f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:show?bytes:enc.encode(decoder.decode(bytes).replace('show_extra: true','show_extra: false'))})));
 const names=Array.from({length:12},(_,i)=>'item'+i).filter(id=>show||id!=='item1'), initial=names.map(id=>record(f,id)), actions:any[]=[];
 const press=(e:any)=>frame(safe(d.send({kind:'input',event:{source:input,repeat:false,timestamp:d.now+1,...e}},1)));
 if(input==='button'){
   f=press({kind:'focus',node_id:'item0'});actions.push(record(f,'item0'));
   for(const id of names.slice(1)){f=press({kind:'focus_next'});actions.push(record(f,id))}
   for(const id of [...names].reverse().slice(1)){f=press({kind:'focus_previous'});actions.push(record(f,id))}
 } else {
   f=press({kind:'scroll',node_id:'root',dx:0,dy:1200});actions.push(record(f,'item11'));
   f=press({kind:'scroll',node_id:'root',dx:0,dy:-1200});actions.push(record(f,'item0'));
 }
 records.push({width,height,shape,show,input,initial,actions,hiddenItem:f.nodes.some(n=>n.id==='item1'),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,show,input,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-42-1 standalone actionless macro grid physical focus next/previous and touch scroll, exact source versus fixture-only local show_extra false.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==24)process.exitCode=1;
