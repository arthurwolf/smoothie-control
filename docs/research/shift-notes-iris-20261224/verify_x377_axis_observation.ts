import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from '../../../packages/contracts/src/index.ts';
import {decode_theme} from '../../../packages/core/src/index.ts';
import {config,Driver,frame,required} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['examples/interface-sets/universal-small/axis-info.yaml','docs/research/shift-notes-iris-20261224/X377-axis-observation-candidate.yaml'];
const records=[],errors=[];const m={value:10,unit:'mm',validity:'known',observed_at:1000};
function snapshot(mode:string,timestamp=1000){return {session_id:1,connection_state:'connected',machine_state:'Idle',timestamp,capabilities:{},axes:mode==='x-known'?{linear:m}:mode==='y-filtered'?{linear:m}:{},machine_axes:mode==='x-known'||mode==='y-filtered'?{linear:m}:{},configured_axes:mode==='unknown'?undefined:mode==='empty'?{}:mode==='y-filtered'?{Y:'linear'}:{X:'linear'},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:mode==='unknown'?{status:'unknown'}:mode==='y-filtered'?{status:'ready',lathe:true}:{status:'ready',cnc:true}}}
for(const [width,height,shape] of [[256,144,'rect'],[240,300,'rect'],[360,360,'round'],[480,220,'rect'],[640,172,'rect'],[800,480,'rect']] as const)for(const mode of ['unknown','empty','mapped-no-reading','x-known','y-filtered'])for(const version of ['before','candidate']){
 const theme=required(decode_theme(await Bun.file('examples/interface-sets/universal-small/theme.yaml').bytes(),DEFAULT_LIMITS));
 const d=new Driver({registry:COMPONENT_REGISTRY,theme,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:height>width?'portrait':'landscape'}});
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 try{
 safe(d.send({kind:'machine_snapshot',snapshot:snapshot(mode) as any}));const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'axis-info.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(paths[version==='before'?0:1]).bytes()})));
 const fallback=f.nodes.find(n=>n.id==='axis_empty_title');const expected=mode==='unknown'?'Axis configuration unavailable':mode==='empty'?'No axes configured':'Axis readings unavailable';
 if(version==='candidate'&&mode!=='x-known'){if(fallback?.text!==expected)throw Error('Fallback expected '+expected+', got '+JSON.stringify(fallback))}
 else if(fallback)throw Error('Unexpected fallback in '+mode);
 for(const label of ['Refresh','Back'])if(!f.nodes.some(n=>n.kind==='button'&&n.text===label))throw Error('Missing '+label);
 if(mode==='x-known'&&!f.nodes.some(n=>n.kind==='text'&&n.text==='10 mm'))throw Error('Missing actual known X reading');
 const recovery=frame(safe(d.send({kind:'machine_snapshot',snapshot:snapshot('x-known',1001) as any})));
 if(recovery.nodes.some(n=>n.id==='axis_empty_title')||!recovery.nodes.some(n=>n.kind==='text'&&n.text==='10 mm'))throw Error('Recovery failed');
 records.push({width,height,shape,version,mode,fallback:fallback?.text??null,controls:f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,label:n.text??n.a11y?.label})),recovered:true,external:0});
 }catch(e){errors.push({width,height,shape,version,mode,error:String(e)})}finally{d.runtime.dispose()}
}
console.log(JSON.stringify({scope:'Passive synthetic axis observations only. No Refresh or Stop activation; source guard/action unchanged.',records,errors},null,2));if(errors.length||records.length!==60)process.exitCode=1;
