import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),src='examples/interface-sets/lathe/fans.yaml',candidate='docs/research/shift-notes-iris-20261224/X150-fans-empty-candidate.yaml';
const paths=[src,candidate,'packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height,shape] of [[800,480,'rect'],[256,144,'rect'],[640,172,'rect'],[360,360,'round']] as const)for(const version of ['before','candidate'])for(const mode of ['loading','error','unknown','empty','unmapped','filtered','one','many','mismatch','mapped-false']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic','read_content'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
const state=(m:string,timestamp=1000)=>({session_id:1,connection_state:'connected',machine_state:'Idle',timestamp,capabilities:{set_output:m==="mapped-false"},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:['loading','error','unknown'].includes(m)?m:'ready',lathe:true,fan:!['mismatch','mapped-false'].includes(m),devices:m==='filtered'?[{id:'vacuum',kind:'switch',label:'Workholding vacuum pump',unit:'switch',role:'aux',controllable:false}]:['one','many','mapped-false'].includes(m)?Array.from({length:m==='many'?3:1},(_,i)=>({id:'fan'+i,kind:'fan',label:'Ventilateur de refroidissement principal, côté opérateur '+i,unit:'pwm',role:'fan',controllable:m==='mapped-false'})):[],unmapped_count:['unmapped','many'].includes(m)?2:0}});
safe(d.send({kind:'machine_snapshot',snapshot:state(mode) as any}));
const q=d.send({kind:'start',interface_id:'lathe',entry_screen:'fans.yaml'}).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(new URL(version==='before'?src:candidate,root)).bytes()})));
function check(m:string){const title=f.nodes.find(n=>n.id==='device_list_status.title'),rows=f.nodes.filter(n=>/^fan_row_\d+$/.test(n.id)),warning=f.nodes.find(n=>n.id==='unmapped_outputs');const expected=m==='loading'?'Reading configuration…':m==='error'?'Cannot read configuration':m==='unknown'?'Configuration unavailable':version==='candidate'&&m==='mismatch'?'Fans not in profile':'No fans available';
if(['one','many','mapped-false'].includes(m)){if(title||rows.length!==(m==='many'?3:1))throw Error('Mapped row or empty gate wrong '+JSON.stringify({title:title?.text,rows:rows.length}));}
else if(title?.text!==expected||rows.length!==0)throw Error('Empty reason/row wrong '+JSON.stringify({title:title?.text,rows:rows.length}));
if(['unmapped','many'].includes(m)?warning?.text!=='2 outputs not configured':!!warning)throw Error('Unmapped warning wrong');
if(version==='candidate'&&title&&title.bounds.height!==title.clip.height)throw Error('Candidate title clipped '+m);
if(warning&&warning.bounds.height!==warning.clip.height)throw Error('Warning clipped');
if(m==='mapped-false'){const identity=f.nodes.find(n=>n.id==='fan_identity_0'),speed=f.nodes.find(n=>n.id==='fan_name_0'),off=f.nodes.find(n=>n.id==='fan_control_0');if(!identity||speed||!off?.interaction.enabled||off.text!=='Set off')throw Error('Mapped Off fallback lost '+JSON.stringify({identity:identity?.text,speed:speed?.text,off:off?.text,enabled:off?.interaction.enabled}));}
return {mode:m,title:title?.text??null,rows:rows.length,warning:warning?.text??null};}
const initial=check(mode);const next=['one','many','mapped-false'].includes(mode)?'unmapped':'many';f=frame(safe(d.send({kind:'machine_snapshot',snapshot:state(next,1001) as any})));const changed=check(next);
records.push({width,height,shape,version,mode,initial,changed,external:0});
}catch(e){errors.push({width,height,shape,version,mode,error:String(e)})}finally{d?.runtime.dispose()}}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Exact native empty/filtered/mapped fan output list and passive profile transitions. No control activation or machine request.',before,stable,records,errors},null,2));if(!stable||errors.length||records.length!==80)process.exitCode=1;
