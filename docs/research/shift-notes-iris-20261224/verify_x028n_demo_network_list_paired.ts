import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['docs/research/shift-notes-iris-20261224/X028N-cloud-demo-network-list-20261229/wifi-networks.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
paths.push('docs/research/shift-notes-iris-20261224/X028N-cloud-demo-network-list-20261229/wifi-networks-candidate.yaml');
const before=await hashes(),bytes=await Bun.file(paths[0]).bytes(),records:any[]=[],errors:any[]=[];
const sparse=Array.from({length:16},(_,i)=>i===15?{ssid:'Synthetic Z',secure:false,rssi:-70}:i===2?{ssid:'Synthetic C',secure:true,rssi:-80}:{});
const cases=[['initial',{}],['empty',{networks:[]}],['scanning',{scanning:true,networks:[{ssid:'Cached network',secure:true,rssi:-70}]}],['error',{scan_error:'Synthetic scan failure',networks:[{ssid:'Cached network',secure:true,rssi:-70}]}],['single',{networks:[{ssid:'Synthetic A',secure:true,rssi:-65}]}],['sparse',{networks:sparse}],['missing-rssi',{networks:[{ssid:'Synthetic A',secure:false}]}],['unknown-security',{networks:[{ssid:'Synthetic A',rssi:-65}]}],['demo',{simulated_scan:true,networks:[]}]];
for(const variant of ["before","candidate"])for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [mode,network] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 passive(d.send({kind:'host_root_changed',root:'network',value:network as any}));const n=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'wifi-networks.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:variant==='before'?bytes:await Bun.file(paths[3]).bytes()})));
 const texts=f.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,label:n.a11y?.label??null,enabled:n.interaction.enabled}));records.push({variant,width,height,shape,mode,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({variant,width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Demo network list synthetic host-root passive observations; no Rescan, select, credential or network action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==108)process.exitCode=1;
