import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X034D-cloud-tutorial-local-editor-20261229';
const paths=[dir+'/home.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [value,commit] of [['0',true],['1',true],['200',true],['250',true],['251',true],['-1',true],['123',false]] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const n=safe(d.send({kind:'start',interface_id:'editor-example',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No source');
 const initial=frame(safe(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 const input=()=>({source:'keyboard' as const,timestamp:d.now+1,repeat:false});
 const q=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:'target',...input()}})));if(q.focus_id!=='target')throw Error('Focus missing');
 const typing=safe(d.send({kind:'input',event:{kind:'text',text:value,edit_mode:'replace',...input()}}));
 const terminal=safe(d.send({kind:'input',event:commit?{kind:'key',key:'Enter',modifiers:[],pressed:true,...input()}:{kind:'back',...input()}}));
 const f=frame(terminal);const diag=[...typing,...terminal].filter(e=>e.kind==='diagnostic').map(e=>e.error);
 const field=f.nodes.find(n=>n.id==='target');const rendered=f.nodes.find(n=>n.id==='committed')?.text??null;
 records.push({width,height,shape,value,commit,initial:initial.nodes.find(n=>n.id==='committed')?.text,field:field?.value??null,rendered,diagnostics:diag,screen:d.runtime.get_snapshot().screen_path,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,value,commit,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-34-1 tutorial local-only number input with supported initial/endpoints/invalid/cancel, no host settings or machine action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==42)process.exitCode=1;
