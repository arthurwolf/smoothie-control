import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X029W-cloud-demo-wifi-parse-20261229';
const paths=[dir+'/wifi.yaml',dir+'/wifi-observation-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const cases=[['connected-different',{state:'connected',ssid:'Synthetic A',ip:'192.0.2.1',rssi:-64,internet:'online'},{wifi:{ssid:'Synthetic B'}},{}],['connecting',{state:'connecting',internet:'checking'},{wifi:{ssid:'Synthetic B'}},{}],['off',{state:'off',internet:'unknown'},{},{}],['failed',{state:'failed',internet:'offline'},{wifi:{ssid:'Synthetic B'}},{}],['no-credentials',{state:'no_credentials'},{},{}],['unknown',{}, {},{}],['success-no-ip',{state:'connected',ssid:'Synthetic A',ip:'192.0.2.1',internet:'online'},{wifi:{ssid:'Synthetic A'}},{ip_test:'success'}],['success-ip',{state:'connected',ssid:'Synthetic A',ip:'192.0.2.1',rssi:-75,internet:'online'},{},{ip_test:'success',public_ip:'198.51.100.2'}],['test-failure',{state:'connected',internet:'offline'},{},{ip_test:'failure',ip_test_error:'Synthetic failure'}]];
for(const variant of ['before','candidate'])for(const [mode,network,settings,live] of cases)for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 passive(d.send({kind:'host_root_changed',root:'network',value:network as any}));passive(d.send({kind:'host_root_changed',root:'settings',value:settings as any}));passive(d.send({kind:'host_root_changed',root:'live',value:live as any}));const n=passive(d.send({kind:'start',interface_id:'3d-printer',entry_screen:'wifi.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 const result=passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[variant==='before'?0:1]).bytes()}));
 const diagnostics=result.filter(e=>e.kind==='diagnostic').map(e=>e.error);
 const rr=result.find(e=>e.kind==='render');const f=rr?.frame;
 const texts=f?.nodes.filter(n=>n.kind==='text'&&n.text).map(n=>({id:n.id,text:n.text}))??[];
 records.push({variant,mode,width,height,shape,diagnostics,texts,externalForwarded:0});
 }catch(e){errors.push({variant,mode,width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Exact demo Wi-Fi screen source parser and passive initial UI only; quoted accessibility label only; no real network access or settings action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==108)process.exitCode=1;
