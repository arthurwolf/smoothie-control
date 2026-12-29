import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X454T-cloud-tune-observations-20261229/tune.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const obs=(value:number,unit='percent',validity='known')=>({value,unit,validity,observed_at:3000});
for(const [width,height,shape] of sizes)for(const key of ['speed','flow','feed'])for(const [mode,o] of [['zero',obs(0)],['fraction',obs(12.5)],['max',obs(key==='feed'?10000:1000)],['above',obs(key==='feed'?10001:1001)],['negative',obs(-1)],['wrong-unit',obs(25,'rpm')],['stale',obs(25,'percent','stale')],['unknown',obs(25,'percent','unknown')],['missing',null]] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const overrides:any={speed:obs(31),flow:obs(42),feed:obs(53)};if(o===null)delete overrides[key];else overrides[key]=o;
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},overrides,alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[],laser:true,extruder:true,cnc:true}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'tune.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const labels=f.nodes.filter(n=>n.id.endsWith('.label')&&['Laser scale','Flow','Feed'].includes(n.text??''));
  const readings=Object.fromEntries(labels.map(n=>[n.text,f.nodes.find(m=>m.id===n.id.replace(/\.label$/,'.value'))?.text??null]));
  const wanted:any={'Laser scale':'31%',Flow:'42%',Feed:'53%'};wanted[{speed:'Laser scale',flow:'Flow',feed:'Feed'}[key]!]=mode==='zero'?'0%':mode==='fraction'?'12.5%':mode==='max'?(key==='feed'?'10000%':'1000%'):mode==='stale'?'Stale':'No reading';
  if(Object.keys(readings).length!==3||Object.entries(wanted).some(([k,v])=>readings[k]!==v))throw Error('Unexpected independent reading '+JSON.stringify({readings,wanted}));
  records.push({width,height,shape,key,mode,readings,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,key,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-454-2 Tune reported override values only, synthetic typed readings, no activation or machine request',before,stable,records,errors},null,2));if(errors.length||records.length!==162||!stable)process.exitCode=1;
