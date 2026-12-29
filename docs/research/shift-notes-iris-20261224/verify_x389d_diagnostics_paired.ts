import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X389D-cloud-diagnostics-observations-20261229/diagnostics.yaml','docs/research/shift-notes-iris-20261224/X389D-cloud-diagnostics-observations-20261229/diagnostics-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),sources=await Promise.all(paths.slice(0,2).map(p=>Bun.file(new URL(p,root)).bytes())),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const v=(value:number,unit='volt',validity='known',observed_at=1000)=>({value,unit,validity,observed_at});
const base={network:{connected:true,ip:'2001:0db8:85a3:0000:0000:8a2e:0370:7334'},probe:'open',power:{state:'on',voltage:v(24.125)}};
const cases=[['baseline',base],['empty-ip',{...base,network:{connected:true,ip:''}}],['missing-ip',{...base,network:{connected:true}}],['missing-probe',{...base,probe:undefined}],['triggered-probe',{...base,probe:'triggered'}],['negative-v',{...base,power:{state:'on',voltage:v(-1)}}],['zero-v',{...base,power:{state:'on',voltage:v(0)}}],['high-v',{...base,power:{state:'on',voltage:v(1001)}}],['wrong-unit',{...base,power:{state:'on',voltage:v(2,'ampere')}}],['stale-age',{...base,power:{state:'on',voltage:v(24,'volt','stale',1000)}}],['future-age',{...base,power:{state:'on',voltage:v(24,'volt','stale',4000)}}],['missing-v',{...base,power:{state:'on'}}]] as const;
for(const [width,height,shape] of sizes)for(const [mode,add] of cases)for(const version of [0,1]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],cnc:true,probe:true},...add} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s},3000));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'diagnostics.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:sources[version]})));
  const nodes=f.nodes.filter(n=>n.kind==='text'&&/^n(1[789]|2[0-6])(\.|$)/.test(n.id)).map(n=>({id:n.id,text:n.text??null}));
  records.push({width,height,shape,mode,version,nodes,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-389-1 diagnostics observations only, synthetic passive no actual commands or devices',before,stable,records,errors},null,2));if(errors.length||records.length!==144||!stable)process.exitCode=1;
