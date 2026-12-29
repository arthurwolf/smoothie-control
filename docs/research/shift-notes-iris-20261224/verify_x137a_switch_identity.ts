import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X137A-cloud-switch-accessible-identity-20261229';
const paths=[dir+'/switches.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const m=(value:number|null,unit='switch',validity='known')=>({value,unit,validity,observed_at:1000});
const cases=[[m(0),m(1)],[m(1),m(0)],[m(0,'switch','stale'),m(1)],[m(-1),m(1,'pwm')],[undefined,m(1)],[m(2),m(0.5)]];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const reverse of [false,true])for(const [ix,[one,two]] of cases.entries()){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const devices=[{id:'lamp',label:'Task lamp',kind:'switch',unit:'switch',role:'',controllable:true},{id:'coolant',label:'Auxiliary pump',kind:'switch',unit:'switch',role:'',controllable:true}];if(reverse)devices.reverse();
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{set_output:true},axes:{},outputs:{...(one?{lamp:one}:{}),...(two?{coolant:two}:{})},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'fixture',laser:true,devices,tool_count:0,unmapped_count:0}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'laser',entry_screen:'switches.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const nodes=f.nodes.filter(n=>n.id.startsWith('switch_')||n.id.startsWith('output_status')).map(n=>({id:n.id,text:n.text??null,kind:n.kind,value:n.value??null,a11y:n.a11y??null,enabled:n.interaction.enabled,focusable:n.interaction.focusable}));
 records.push({width,height,shape,reverse,ix,devices:devices.map(d=>d.label),nodes,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,reverse,ix,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-137-1 passive repeated switch accessibility label and known/stale/invalid/unknown reading representation, reordered synthetic device identities; no focus or activation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==72)process.exitCode=1;
