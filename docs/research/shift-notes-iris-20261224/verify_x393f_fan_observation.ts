import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X393F-cloud-fan-observation-20261229/fan.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const obs=(value:number,unit='pwm',validity='known')=>({value,unit,validity,observed_at:3000});
const cases=[...Array.from([0,1,64,128,191,255],v=>['pwm-'+v,obs(v)]),['negative',obs(-1)],['too-high',obs(256)],['wrong-unit',obs(64,'percent')],['stale',obs(64,'pwm','stale')],['unknown',obs(64,'pwm','unknown')],['missing',null]];
for(const [width,height,shape] of sizes)for(const [mode,o] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const id='fixture-fan';const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:o?{[id]:o}:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',devices:[{id,kind:'fan',label:'Fixture fan',unit:'pwm',role:'fan',controllable:false}],fan:true,fan_output:id,fan_unit:'pwm',fan_outputs:[{id,unit:'pwm'}]}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'fan.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const nodes=f.nodes.filter(n=>n.id.startsWith('fan_readback_status')||n.id.startsWith('n11.')||n.id.startsWith('n10.')||n.text?.startsWith('Output mapping')||n.text?.includes('Reported output')).map(n=>({id:n.id,kind:n.kind,text:n.text??null}));
  records.push({width,height,shape,mode,nodes,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-393-1 mapped default fan reading only; synthetic no activation, no real output',before,stable,records,errors},null,2));if(errors.length||records.length!==72||!stable)process.exitCode=1;
