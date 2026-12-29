import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from '../../../packages/contracts/src/index.ts';
import {decode_theme} from '../../../packages/core/src/index.ts';
import {config,Driver,frame,required} from '../../../packages/core/src/test/runtime_helpers.ts';
const paths=['examples/interface-sets/universal-small/home.yaml','docs/research/shift-notes-iris-20261224/X400-door-home-candidate.yaml'];
const records=[],errors=[];
for(const [width,height,shape] of [[256,144,'rect'],[240,300,'rect'],[360,360,'round'],[480,220,'rect'],[640,172,'rect'],[800,480,'rect']] as const)for(const mode of ['open','closed','missing','stale-export','unexpected','no-door-profile'])for(const scheme of ['blueprint'])for(const version of ['before','candidate']){
 const theme=required(decode_theme(await Bun.file(scheme==='light'?'themes/light.yaml':'examples/interface-sets/universal-small/theme.yaml').bytes(),DEFAULT_LIMITS));
 const d=new Driver({registry:COMPONENT_REGISTRY,theme,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 try{
 const snap={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},door:mode==='missing'||mode==='no-door-profile'?undefined:mode==='stale-export'?'unknown':mode==='unexpected'?'unrecognized':mode,interface_profile:mode==='no-door-profile'?{status:'ready',printer:true}:{status:'ready',laser:true}};
 if(mode==='unexpected'){
  let rejected=false;try{safe(d.send({kind:'machine_snapshot',snapshot:snap as any}))}catch(e){if(String(e)==='Error: limit_exceeded: Typed host envelope exceeds resource or scalar limits')rejected=true;else throw e}
  if(!rejected)throw Error('Unexpected raw enum not rejected');
  records.push({width,height,scheme,version,mode,raw_enum_rejected:true,external:0});continue;
 }
 safe(d.send({kind:'machine_snapshot',snapshot:snap as any}));const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(paths[version==='before'?0:1]).bytes()})));
 const leds=f.nodes.filter(n=>/^(home_door|n39|n44|n20)_door_light(_closed)?$/.test(n.id));const known=mode==='open'||mode==='closed';if(leds.length!==(known?1:0))throw Error('Wrong door lamp count '+leds.length);
 const expected=version==='candidate'?(mode==='open'?'Door open':'Door closed'):'Door open';
 if(known&&leds[0].a11y.label!==expected)throw Error('Wrong accessible label '+JSON.stringify(leds[0].a11y));
 const lamp=f.nodes.find(n=>/^(home_door|n39|n44|n20)_door_light(_closed)?\.lamp$/.test(n.id));if(known&&!lamp)throw Error('Missing actual lamp');
 const texts=f.nodes.filter(n=>['home_door','n39','n44','n20'].includes(n.id)&&n.kind==='text').map(n=>n.text);
 const expectedStatuses=known?[mode,'Door '+mode]:version==='candidate'?['No reading','Door No reading']:mode==='missing'||mode==='no-door-profile'?['No reading','Door No reading']:['unknown','Door unknown'];
 const expectText=texts.find(t=>expectedStatuses.includes(t));if(!expectText&&!(mode==='no-door-profile'||version==='before'&&!known&&!leds.length))throw Error('Wrong actual status text '+JSON.stringify(texts));
 records.push({width,height,scheme,version,mode,label:leds[0]?.a11y.label??null,status:expectText,lampDraw:lamp?.draw??null,external:0});
 }catch(e){errors.push({width,height,scheme,version,mode,error:String(e)})}finally{d.runtime.dispose()}
}
console.log(JSON.stringify({scope:'Passive door observation only, no laser or playback commands. Native service exports stale door labels as unknown; no separate age is represented by this field.',records,errors},null,2));if(errors.length||records.length!==72)process.exitCode=1;
