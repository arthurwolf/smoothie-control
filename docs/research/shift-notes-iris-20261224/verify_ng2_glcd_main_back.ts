import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),home='examples/interface-sets/smoothie-glcd/home.yaml',main='examples/interface-sets/smoothie-glcd/main.yaml',candidate='docs/research/shift-notes-iris-20261224/NG2-glcd-main-no-empty-candidate.yaml',files=[home,main,candidate,'examples/interface-sets/smoothie-glcd/custom.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(files.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));}
const before=await hashes(),records=[],errors=[];
for(const [width,height,shape] of [[640,480,'rect'],[800,480,'rect'],[480,480,'rect'],[320,320,'round'],[256,144,'rect'],[640,172,'rect'],[480,220,'rect'],[300,240,'rect']] as const)for(const devices of [false,true])for(const version of ['before','candidate']){
let d:Driver|undefined;try{
d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:height>width?'portrait':'landscape'}});
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.map(e=>e.kind)));return es};
safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',extruder:devices,probe:devices}} as any}));
const h=safe(d.send({kind:'start',interface_id:'smoothie-glcd',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!h||h.kind!=='read_content')throw Error('No home source');
const load=async(e:any,path:string)=>frame(safe(d!.send({kind:'content_loaded',key:e.key,path:e.path,bytes:await Bun.file(new URL(path,root)).bytes()})));
let f=await load(h,home);
function activate(id:string){const focus=frame(safe(d!.send({kind:'input',event:{kind:'focus',node_id:id,source:'button',timestamp:d!.now+1,repeat:false}})));if(focus.focus_id!==id)throw Error('Focus mismatch '+id);return safe(d!.send({kind:'input',event:{kind:'activate',source:'button',timestamp:d!.now+1,repeat:false}}));}
const menu=f.nodes.find(n=>n.kind==='button'&&n.text==='Menu');if(!menu)throw Error('No Menu button');const q=activate(menu.id).find(e=>e.kind==='read_content');if(!q||q.path!=='main.yaml')throw Error('Wrong Main request');f=await load(q,version==='before'?main:candidate);
const names=f.nodes.filter(n=>n.kind==='button').map(n=>n.text);
if((names.includes('Watch')&&names.includes('Custom · empty'))!==(version==='before'))throw Error('Duplicate/empty not correctly hidden');
if((names.includes('Filament')||names.includes('Extruder'))!==devices||names.includes('Probe')!==devices)throw Error('Profile gates changed');
const back=f.nodes.find(n=>n.kind==='button'&&n.text==='Back');if(!back)throw Error('Back absent');
const effects=activate(back.id),next=effects.find(e=>e.kind==='read_content');let returned=false;
if(next){if(next.path!=='home.yaml')throw Error('Wrong Back request '+next.path);f=await load(next,home);}else f=frame(effects);
returned=f.nodes.some(n=>n.kind==='button'&&n.text==='Menu');if(!returned)throw Error('Back did not restore Watch');
records.push({width,height,shape,devices,version,names,back:back.id,returned,external:0});
}catch(e){errors.push({width,height,shape,devices,version,error:String(e)})}finally{d?.runtime.dispose()}}
console.log(JSON.stringify({scope:'Exact native synthetic Watch→Menu→Back, no linked Prepare or any machine controls loaded/activated',before,stable:JSON.stringify(before)===JSON.stringify(await hashes()),records,errors},null,2));
