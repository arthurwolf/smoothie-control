import {expect,it} from 'bun:test';
import {validate_favorite_configuration} from '../index.ts';
import {COMPONENT_REGISTRY} from '@smoothie-control/contracts';
import {Driver,encode,frame,load_authored_screen,screen} from './runtime_helpers';
it('accepts bounded stable favorites and rejects ambiguous identifiers, unsafe paths and executable payloads',()=>{
 const entry={id:'prepare',label:'Prepare printer',action:{kind:'open_screen',path:'prepare.yaml'}};
 expect(validate_favorite_configuration({version:1,entries:[entry,{id:'park',label:'Park',action:{kind:'run_macro',macro_id:'park'}}]})).toBe(true);
 for(const value of [{version:2,entries:[]},{version:1,entries:[entry,entry]},{version:1,entries:[{...entry,id:'../x'}]},{version:1,entries:[{...entry,label:''}]},{version:1,entries:[{...entry,label:'é'.repeat(65)}]},{version:1,entries:[{...entry,action:{kind:'open_screen',path:'../unsafe.yaml'}}]},{version:1,entries:[{...entry,action:{kind:'home'}}]},{version:1,entries:[{...entry,extra:'ignored'}]},{version:1,entries:Array.from({length:33},(_,index)=>({...entry,id:`entry-${index}`}))}])expect(validate_favorite_configuration(value)).toBe(false);
 expect(validate_favorite_configuration({version:1,entries:[]})).toBe(true);
});
it('opens a relocated screen only after explicitly activating its saved favorite',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 const origin=frame(driver.load(screen('origin',[{id:'origin-action',kind:'button',text:'Origin'}],
     {initial_focus:'origin-action'})));
 const effects=driver.send({kind:'gesture_action',action:{kind:'favorites'},favorites:{version:1,entries:[{id:'prepare',label:'Preparation',action:{kind:'open_screen',path:'prepare.yaml'}}]}});
 const read=effects.find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No favorites read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/favorites.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});const list=frame(opened).nodes.find(node=>node.kind==='list');if(!list)throw Error('No favorites list');
 expect(list.list_items).toEqual([{key:'prepare',text:'Preparation',value:{kind:'open_screen',path:'prepare.yaml'}}]);expect(opened.some(effect=>effect.kind==='machine_request'||effect.kind==='read_content')).toBe(false);
 driver.send({kind:'input',event:{kind:'focus',node_id:list.id,source:'button',timestamp:driver.now+1,repeat:false}});
 const activated=driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}});
 expect(activated.find(effect=>effect.kind==='read_content')?.path).toBe('prepare.yaml');expect(activated.some(effect=>effect.kind==='machine_request')).toBe(false);
 const target=activated.find(effect=>effect.kind==='read_content');
 if(!target||target.kind!=='read_content')throw Error('No shortcut destination read');
 const canonical='shared/machine-v1/prepare.yaml';
 const legacy=screen('prepare',[],{extensions:{'smoothie-control:route-alias':{
  kind:'navigate',target:canonical,arguments:{},
 }}});
 const following=driver.send({kind:'content_loaded',key:target.key,path:target.path,bytes:encode(JSON.stringify(legacy))});
 const read_canonical=following.find(effect=>effect.kind==='read_content');
 if(!read_canonical)throw Error('No relocated destination read');
 expect(read_canonical.path).toBe(canonical);
 expect(read_canonical.interface_id).toBe(target.interface_id);
 const prepared=screen('shared-prepare',[{id:'tone',kind:'button',text:'Tone',
  events:{activate:[{kind:'play_sound',tone:{frequency_hz:600,duration_ms:70}}]},
 }],{initial_focus:'tone'});
 driver.send({kind:'content_loaded',key:read_canonical.key,path:canonical,bytes:encode(JSON.stringify(prepared))});
 expect(driver.runtime.get_snapshot().screen_path).toBe(canonical);
 const tone=driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}});
 expect(tone.find(effect=>effect.kind==='sound_request')?.request).toMatchObject({
  interface_id:target.interface_id,tone:{frequency_hz:600,duration_ms:70},
 });
 const returned=driver.send({kind:'input',event:{kind:'back',source:'button',timestamp:driver.now+1,repeat:false}});
 expect(driver.runtime.get_snapshot().screen_path).toBe('origin.yaml');
 expect(frame(returned).focus_id).toBe(origin.focus_id);
});

it.each(['gesture','plugin'] as const)('opens shared Preferences through the %s lane',async lane=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 try{
  const start=driver.send({kind:'start',interface_id:'cnc',entry_screen:'test-origin.yaml'})
   .find(effect=>effect.kind==='read_content');
  if(!start)throw Error('Missing fixture origin read');
  const origin=screen('origin',[{id:'origin',kind:'button',text:'Origin'}],{initial_focus:'origin'});
  driver.send({kind:'content_loaded',key:start.key,path:start.path,bytes:encode(JSON.stringify(origin))});
  const parent=driver.runtime.get_snapshot();
  driver.load(screen('caller',[{id:'caller',kind:'button',text:'Caller'}],{initial_focus:'caller'}));
  const key={session_id:start.key.session_id,request_id:8100};
  if(lane==='plugin'){
   driver.send({kind:'plugin_scene',session_id:9,screen:screen('guest',[
    {id:'guest',kind:'button',text:'Guest'},
   ],{initial_focus:'guest'}),scene_revision:1});
  }
  const caller=driver.runtime.get_snapshot();
  const effects=lane==='gesture'
   ?driver.send({kind:'gesture_action',action:{kind:'open_screen',path:'shared/machine-v1/preferences.yaml'}})
   :driver.send({kind:'plugin_action',key,plugin_session_id:9,action:{kind:'navigate',mode:'push',target:'shared/machine-v1/preferences.yaml'}});
  const read=effects.find(effect=>effect.kind==='read_content');
  if(!read)throw Error('Missing Preferences content request');
  const shared='shared/machine-v1/preferences.yaml';
  expect(read.path).toBe(shared);
  const opened=await load_authored_screen(driver,read,shared);
  expect(opened.some(effect=>effect.kind==='machine_request')).toBe(false);
  expect(driver.runtime.get_snapshot().screen_path).toBe(shared);
  if(lane==='plugin')expect(opened.find(effect=>effect.kind==='request_completed'&&effect.key.request_id===key.request_id))
   .toMatchObject({result:{ok:true}});
  const expected=lane==='gesture'?parent:caller;
  const restored=frame(driver.send({kind:'input',event:{kind:'back',source:'button',timestamp:driver.now+1,repeat:false}}));
  expect(restored.screen_instance_id).toBe(expected.screen_instance_id);
  expect(restored.focus_id).toBe(expected.focus_id);
 }finally{
  driver.runtime.dispose();
 }
});
