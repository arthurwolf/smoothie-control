import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from '../../../packages/contracts/src/index.ts';
import {decode_theme} from '../../../packages/core/src/index.ts';
import {config,Driver,frame,required} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X449W-cloud-stop-warning-20261229/stop.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm','themes/light.yaml','examples/interface-sets/universal-small/theme.yaml'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const mode of ['unknown','running','alarm','idle','hold'])for(const scheme of ['light','blueprint'])for(const support of [false,undefined]){
 const theme=required(decode_theme(await Bun.file(paths[scheme==='light'?3:4]).bytes(),DEFAULT_LIMITS));
 const d=new Driver({registry:COMPONENT_REGISTRY,theme,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const m=mode==='unknown'?'unknown':mode==='running'?'Run':mode==='alarm'?'Alarm':mode==='hold'?'Hold':'Idle';const s={session_id:1,connection_state:'connected',machine_state:m,timestamp:mode==='unknown'?0:3000,status_observed_at:mode==='unknown'?0:3000,capabilities:support===undefined?{}:{stop:false},axes:{},outputs:{},temperatures:{},alarms:mode==='alarm'?['Synthetic alarm']:[],job:{state:mode==='running'?'running':'unknown'},interface_profile:{status:'ready',source:'synthetic',devices:[]}};
 passive(d.send({kind:'machine_snapshot',snapshot:s as any}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'stop.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null}));const warning=texts.find(n=>n.text?.includes('not an E-stop')||n.text?.includes('Not an E-stop'));
 records.push({width,height,shape,mode,scheme,support:support??null,warning:warning??null,texts,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,scheme,support:support??null,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Read-only software-stop limitation text, no stop activation or request, absent and false capability only',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==120)process.exitCode=1;
