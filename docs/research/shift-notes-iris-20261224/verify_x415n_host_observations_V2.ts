import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X415N-cloud-host-network-20261229/live-network-exact.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const ip='2001:db8:1234:5678:abcd:ef01:2345:6789',ssid='ABCDEFGHIJKLMNOPQRSTUVWXYZ123456';
const rssi=(value:number,unit='dbm',validity='known',observed_at=1000)=>({value,unit,validity,observed_at});
const cases=[
 {name:'connected-long',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(-64)}},
 {name:'host-off-controller-on',connection_state:'connected',network:{connected:false,ip,ssid,rssi:rssi(-64)}},
 {name:'host-unknown-controller-on',connection_state:'connected',network:{ip,ssid,rssi:rssi(-64)}},
 {name:'host-on-controller-off',connection_state:'disconnected',network:{connected:true,ip,ssid,rssi:rssi(-64)}},
 {name:'host-off-controller-off',connection_state:'disconnected',network:{connected:false,ip,ssid,rssi:rssi(-64)}},
 {name:'host-unknown-controller-off',connection_state:'disconnected',network:{ip,ssid,rssi:rssi(-64)}},
 {name:'empty-fields',connection_state:'connected',network:{connected:true,ip:'',ssid:'',rssi:rssi(0)}},
 {name:'zero-signal',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(0)}},
 {name:'negative-bound',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(-127)}},
 {name:'below-bound',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(-128)}},
 {name:'positive-invalid',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(1)}},
 {name:'fractional-invalid',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(-31.5)}},
 {name:'wrong-unit',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(-31,'volt')}},
 {name:'stale-past',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(-64,'dbm','stale',1000)}},
 {name:'stale-future',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(-64,'dbm','stale',999999)}},
 {name:'stale-zero-clock',connection_state:'connected',network:{connected:true,ip,ssid,rssi:rssi(-64,'dbm','stale',0)}},
 {name:'missing-network',connection_state:'connected'},
];
for(const [width,height,shape] of sizes){
 for(const c of cases){
  const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
  try{
   const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('Unexpected external effect, discarded');return e;};
   const snapshot={session_id:1,connection_state:c.connection_state,machine_state:'Idle',timestamp:3000,status_observed_at:3000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...('network' in c?{network:c.network}:{})} as any;
   passive(d.send({kind:'machine_snapshot',snapshot},3000));
   const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'live-network.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No screen');
   const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
   const observations=f.nodes.filter(n=>['n7','n10','n13','n16'].some(id=>n.id===id||n.id.startsWith(id+'::')||n.id.startsWith(id+'__')||n.id.startsWith(id+'.')||n.id.startsWith(id+'/'))).map(n=>n);
   records.push({width,height,shape,case:c.name,observations,buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text})),externalForwarded:0});
  }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
 }
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Passive host-network observations cross controller connection (original astra-415-1/2 subclauses only), actual native WASM; no network access or controller commands.',before,stable,records,errors},null,2));if(errors.length||records.length!==102||!stable)process.exitCode=1;
