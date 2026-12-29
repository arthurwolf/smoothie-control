import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X050E-cloud-console-edit-review-20261229';
const paths=[dir+'/console.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const first='TEST  LOCAL REVIEW',second='Changed  draft';
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const ending of ['commit','cancel','empty'] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{console:true},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'cnc',entry_screen:'console.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 let f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const read=(x:any)=>({field:x.nodes.find((n:any)=>n.id==='console_text')?.value??null,review:x.nodes.find((n:any)=>n.id==='review_line')?.text??null,buttons:x.nodes.filter((n:any)=>n.kind==='button').map((n:any)=>({id:n.id,text:n.text,enabled:n.interaction.enabled})),focus:x.focus_id??null});
 const press=(e:any)=>frame(safe(d.send({kind:'input',event:{source:'keyboard',repeat:false,timestamp:d.now+1,...e}},1)));
 const initial=read(f);press({kind:'focus',node_id:'console_text'});press({kind:'text',text:first,edit_mode:'replace'});f=press({kind:'key',key:'Enter',pressed:true,modifiers:[]});const reviewed=read(f);
 f=press({kind:'focus',node_id:'console_text'});const focused=read(f);
 f=press({kind:'text',text:ending==='empty'?'':second,edit_mode:'replace'});const edited=read(f);
 f=press(ending==='cancel'?{kind:'back'}:{kind:'key',key:'Enter',pressed:true,modifiers:[]});const terminal=read(f);
 records.push({width,height,shape,ending,initial,reviewed,focused,edited,terminal,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,ending,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-50-1 local-only console draft review and edit/cancel/existing Send visibility; synthetic inert text only; never focus or activate Send.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==18)process.exitCode=1;
