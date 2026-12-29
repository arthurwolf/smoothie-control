import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame,screen,encode} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),records=[],errors=[];
const p='docs/research/shift-notes-iris-20261224/X433R-cloud-route-20261229/';
const paths=[p+'peripherals-exact.yaml',p+'heater-presets-exact.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
async function hashes(){return Object.fromEntries(await Promise.all(paths.map(async x=>[x,createHash('sha256').update(await Bun.file(new URL(x,root)).bytes()).digest('hex')])))}
const before=await hashes();
const source=await Bun.file(new URL(paths[0],root)).bytes(), heater=await Bun.file(new URL(paths[1],root)).bytes();
const flags=[['extruder','Hotend','heater-presets.yaml'],['heated_bed','Heated bed','heater-presets.yaml'],['fan','Cooling fan','fan.yaml'],['probe','Probe','probe.yaml'],['laser','Laser controls','laser-setup.yaml'],['plotter','Pen / media','pen.yaml'],['lathe','Turning setup','turning.yaml']] as const;
const scenarios=[['none',[],0,false],...flags.map(([key])=>[key,[key],0,false]),['spindle-zero',[],0,true],['spindle-zero-unmapped',[],0,true],['spindle-wrong-unit',[],1,true],['spindle-one',[],1,true],['spindle-two',[],2,true],['spindle-false-two',[],2,false],['mixed',['extruder','fan','probe'],2,true],['maximum',flags.map(f=>f[0]),16,true]] as const;
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error(JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
for(const [width,height,shape] of sizes)for(const [scenario,on,count,spindle] of scenarios){
 const output=scenario==='spindle-zero-unmapped'?'':'spindle-0',unit=scenario==='spindle-wrong-unit'?'mm':'rpm';
 const precision=['extruder','heated_bed','fan'].some(x=>(on as readonly string[]).includes(x))||(spindle&&output!==''&&['rpm','normalized'].includes(unit));
 const expected:Record<string,string>=precision?{'Precision output controls':'output-editors.yaml'}:{};
 for(const [key,title,path] of flags)if((on as readonly string[]).includes(key))expected[title]=path;
 if(spindle)expected[count<=1?'Spindle':'Spindles']=count<=1?'spindle.yaml':'spindles.yaml';
 // No actions beyond safe navigation are performed. Stop at emitted route request except both
 // Heater labels are checked through the exact real heater destination, without its actions.
 const destinations=[...Object.entries(expected),["__visibility__",""]];
 for(const [name,path] of destinations){let d:Driver|undefined;try{
  d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
  const device=Array.from({length:count},(_,i)=>({kind:'spindle',id:'spindle-'+i,label:'Spindle '+i,unit:'rpm',role:'spindle',controllable:true}));
  const profile={status:'ready',source:'/sd/config.ini',printer:(on as readonly string[]).includes('extruder'),cnc:spindle,spindle,tool_count:1,unmapped_count:0,hotend_output:'hotend-a',bed_output:'bed-a',fan_output:'fan-a',spindle_output:output,hotend_unit:'celsius',bed_unit:'celsius',fan_unit:'percent',spindle_unit:unit,devices:device,...Object.fromEntries(flags.map(([key])=>[key,(on as readonly string[]).includes(key)]))};
  safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:profile}as any}));
  const q=safe(d.send({kind:'start',interface_id:'universal-small',entry_screen:'peripherals.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('no initial content');
  let f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:source})));
  const names=f.nodes.filter(n=>n.kind==='button'&&n.text&&n.text!=='Back'&&n.text!=='Stop'&&n.text!=='Home').map(n=>n.text==='Setpoints'?'Precision output controls':n.text);
  const sorted=(a:string[])=>JSON.stringify([...a].sort());if(sorted(names)!==sorted(Object.keys(expected)))throw Error('visible route mismatch '+JSON.stringify({expected:Object.keys(expected),actual:names}));
  if(name==='__visibility__'){records.push({width,height,shape,scenario,name,path,visibleRoutes:names,external:0});continue;}
  const node=f.nodes.find(n=>n.kind==='button'&&(n.text===name||(name==='Precision output controls'&&n.text==='Setpoints')));
  if(!node||!node.interaction.enabled)throw Error('route absent '+name);
  const e=safe(d.send({kind:'input',event:{kind:'focus',node_id:node.id,source:'button',repeat:false,timestamp:d.now+1}}));if(e.some(x=>x.kind==='render'))f=frame(e);
  if(!f.nodes.some(n=>n.id===node.id&&n.interaction.focused))throw Error('no focus '+name);
  const a=safe(d.send({kind:'input',event:{kind:'activate',source:'button',repeat:false,timestamp:d.now+1}})); const r=a.filter(x=>x.kind==='read_content');
  if(r.length!==1||r[0].path!==path)throw Error('wrong route '+name+' '+JSON.stringify(r));
  let destinationTitle:null|string=null;
  if(path==='heater-presets.yaml'){const u=frame(safe(d.send({kind:'content_loaded',key:r[0].key,path:r[0].path,bytes:heater})));const titles=name==='Hotend'?['Hotend']:['Heated bed','Bed heat']; const title=u.nodes.find(n=>titles.includes(n.text??''))?.text;
   if(!title)throw Error('heater argument mismatch '+name+' '+u.nodes.map(n=>n.text).filter(Boolean).join('|'));
   destinationTitle=title;
  }
  records.push({width,height,shape,scenario,name,path,destinationTitle,visibleRoutes:names,external:0});
 }catch(e){errors.push({width,height,shape,scenario,name,path,error:String(e)})}finally{d?.runtime.dispose()}}
}
const expectedCount=sizes.length*scenarios.reduce((s,[scenario,on,count,spindle])=>s+1+on.length+(spindle?1:0)+(['extruder','heated_bed','fan'].some(x=>(on as readonly string[]).includes(x))||(spindle&&scenario!=='spindle-zero-unmapped'&&scenario!=='spindle-wrong-unit')?1:0),0);
const stable=JSON.stringify(before)===JSON.stringify(await hashes());
console.log(JSON.stringify({scope:'Original astra-433-1 independent current peripheral route behavior. Actual exact native engine, synthetic profiles, no output action. Non-heater routes verified at emitted content request; heater argument verified through actual destination title. No screenshot/layout or hardware qualification.',before,stable,expectedCount,records,errors},null,2));if(errors.length||records.length!==expectedCount||!stable)process.exitCode=1;
