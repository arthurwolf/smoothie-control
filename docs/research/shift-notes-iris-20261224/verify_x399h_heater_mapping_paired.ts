import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X399H-cloud-heater-mapping-20261229/heaters.yaml','docs/research/shift-notes-iris-20261224/X399H-cloud-heater-mapping-20261229/heaters-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),sources=await Promise.all(paths.slice(0,2).map(p=>Bun.file(new URL(p,root)).bytes())),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const hot=(i:number)=>({id:'h'+i,kind:'hotend',label:'Duplicate hotend',unit:'celsius',role:'hotend',tool:i,controllable:false});
const bed=(i:number)=>({id:'b'+i,kind:'heater',label:'Duplicate bed',unit:'celsius',role:'bed',controllable:false});
const chamber={...bed(99),role:'chamber',label:'Chamber'};
const cases=[['empty',[],false,false,'','ready'],['loading',[],false,false,'','loading'],['error',[],false,false,'','error'],['unknown',[],false,false,'','unknown'],['hotend',[hot(0)],true,false,'','ready'],['bed',[bed(0)],false,true,'b0','ready'],['bed-no-default',[bed(0)],false,true,'','ready'],['bed-default-missing',[bed(0)],false,true,'b9','ready'],['chamber-only',[chamber],false,true,'b99','ready'],['mixed',[hot(0),hot(1),bed(0),chamber,bed(1)],true,true,'b0','ready'],['max',[...Array.from({length:16},(_,i)=>hot(i)),...Array.from({length:16},(_,i)=>bed(i))],true,true,'b0','ready'],['flags-false',[hot(0),bed(0)],false,false,'b0','ready'],['last-visible-bed',[...Array.from({length:15},(_,i)=>({...chamber,id:'c'+i})),bed(0)],false,true,'','ready'],['beyond-visible-bed',[...Array.from({length:16},(_,i)=>({...chamber,id:'c'+i})),bed(0)],false,true,'b0','ready']] as const;
for(const [width,height,shape] of sizes)for(const [mode,devices,extruder,heated_bed,bed_output,status] of cases)for(const version of [0,1]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  const s={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status,source:'synthetic',devices,extruder,heated_bed,bed_output,hotend_output:extruder?'h0':'',tool_count:extruder?devices.filter(x=>x.kind==='hotend').length:0,unmapped_count:0}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'heaters.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:sources[version]})));
  const cards=f.nodes.filter(n=>/^hotend_card_\d+$|^heater_card_\d+$/.test(n.id)).map(n=>({id:n.id,kind:n.kind}));const empty=f.nodes.find(n=>n.id==='device_list_status.title')?.text??null;
  records.push({width,height,shape,mode,version,cards,empty,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-399-1 heater list population/empty state only synthetic passive no actions',before,stable,records,errors},null,2));if(errors.length||records.length!==168||!stable)process.exitCode=1;
