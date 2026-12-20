// Ours
import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY,type CoreEffect} from '@smoothie-control/contracts';
import {Driver,frame,screen} from './runtime_helpers';

/** Open the actual device template against an isolated authoritative host snapshot. */
async function open_settings(available=true,action_parameters:Record<string,string|number>={kind:'context_menu'},selected_available=true):Promise<{driver:Driver;effects:readonly CoreEffect[]}> {
 const driver=new Driver({registry:COMPONENT_REGISTRY,controls:'two_button'});
 driver.load(screen('home'));
 driver.send({kind:'host_root_changed',root:'settings',value:{gestures:{destinations:[{key:"prepare.yaml",text:"Preparation"}],macros:[{key:"park",text:"Park"}],action_parameters,selected_available,capability_status:selected_available?"":"Hold repeat reserves this button",available,busy:false,status:'Saved',profile_label:'Two buttons',long_ms:650,gap_ms:300,selected_slot:'enter-long',slot_entries:[{key:'enter-long',text:'Enter / Select — long press'},{key:'next-double',text:'Next — double click'}],selected_action:'context_menu',action_entries:[{key:'context_menu',text:'Contextual actions'},{key:'home',text:'Home'}]}},rejected:[]});
 const read=driver.send({kind:'navigate',target:'shared/gestures-v1/settings.yaml',mode:'push'}).find(effect=>effect.kind==='read_content');
 if(!read||read.kind!=='read_content')throw Error('Expected settings content read');
 const file=Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/settings.yaml',import.meta.url));
 expect(await file.exists()).toBe(true);
 const effects=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes:new Uint8Array(await file.arrayBuffer())});
 if(!effects.some(effect=>effect.kind==='render'))throw Error(JSON.stringify(driver.runtime.get_snapshot().last_error));
 return {driver,effects};
}

it('shows authoritative gesture timings and physical button names in the device YAML editor',async()=>{
 const {effects}=await open_settings();const nodes=frame(effects).nodes;
 expect(nodes.find(node=>node.id==='gesture_settings_long')?.value).toBe(650);
 expect(nodes.find(node=>node.id==='gesture_settings_gap')?.value).toBe(300);
 expect(nodes.find(node=>node.id==='gesture_settings_slots')?.list_items?.[1]?.text).toContain('Next');
 expect(nodes.find(node=>node.id==='gesture_settings_status')?.text).toBe('Saved');
});

it('requests slot selection and an inert tester through settings effects without executing bindings',async()=>{
 const {driver}=await open_settings();
 const selected=driver.send({kind:'input',event:{kind:'select_item',node_id:'gesture_settings_slots',item_key:'next-double',timestamp:driver.now+1,source:'touch',repeat:false}});
 expect(selected.find(effect=>effect.kind==='setting_write')).toMatchObject({kind:'setting_write',key:'gestures.slot',value:'next-double'});
 driver.send({kind:'input',event:{kind:'focus',node_id:'gesture_settings_test',timestamp:driver.now+1,source:'button',repeat:false}});
 const tested=driver.send({kind:'input',event:{kind:'activate',timestamp:driver.now+1,source:'button',repeat:false}});
 expect(tested.find(effect=>effect.kind==='setting_write')).toMatchObject({kind:'setting_write',key:'gestures.test',value:true});
 expect([...selected,...tested].some(effect=>effect.kind==='machine_request'||effect.kind==='read_content')).toBe(false);
});

it('hides unavailable editors even with a retained destination and keeps independent settings accessible',async()=>{
 const {effects}=await open_settings(false,{kind:'open_screen',path:'screens/job.yaml'});
 const nodes=frame(effects).nodes;
 for(const id of ['slots','actions','long','gap','test','path','destinations']){
  expect(nodes.some(node=>node.id==='gesture_settings_'+id)).toBe(false);
 }
 for(const id of ['inputs','favorites','reduced_motion','close']){
  expect(nodes.some(node=>node.id==='gesture_settings_'+id)).toBe(true);
 }
});

it('shows only parameters belonging to the selected device action',async()=>{
 const {effects}=await open_settings(true,{kind:'open_screen',path:'screens/job.yaml'});
 const nodes=frame(effects).nodes;
 expect(nodes.find(node=>node.id==='gesture_settings_path')?.value).toBe('screens/job.yaml');
 expect(nodes.some(node=>node.id==='gesture_settings_macro')).toBe(false);
 expect(nodes.some(node=>node.id==='gesture_settings_levels')).toBe(false);
 const parent=await open_settings(true,{kind:'parent',levels:3});
 expect(frame(parent.effects).nodes.find(node=>node.id==='gesture_settings_levels')?.value).toBe(3);
 expect(frame(parent.effects).nodes.some(node=>node.id==='gesture_settings_path')).toBe(false);
});

it('chooses validated destination and macro rows without running the selected action',async()=>{
 for(const [kind,node,key,value] of [['open_screen','destinations','path','prepare.yaml'],['run_macro','macros','macro_id','park']] as const){
  const {driver,effects}=await open_settings(true,{kind});
  expect(frame(effects).nodes.find(candidate=>candidate.id===`gesture_settings_${node}`)?.list_items?.[0]?.key).toBe(value);
  const selected=driver.send({kind:'input',event:{kind:'select_item',node_id:`gesture_settings_${node}`,item_key:value,timestamp:driver.now+1,source:'touch',repeat:false}});
  expect(selected.find(effect=>effect.kind==='setting_write')).toMatchObject({kind:'setting_write',key:`gestures.parameter.${key}`,value});
  expect(selected.some(effect=>effect.kind==='machine_request'||effect.kind==='read_content')).toBe(false);
 }
});

it('explains reserved repeat buttons while keeping other settings accessible',async()=>{
 const {effects}=await open_settings(true,{kind:'open_screen',path:'prepare.yaml'},false);
 const nodes=frame(effects).nodes;
 for(const id of ['gesture_settings_actions','gesture_settings_path','gesture_settings_destinations'])expect(nodes.find(node=>node.id===id)?.interaction.enabled).toBe(false);
 expect(nodes.find(node=>node.id==='gesture_settings_capability')?.text).toContain('repeat');
 expect(nodes.find(node=>node.id==='gesture_settings_slots')?.interaction.enabled).toBe(true);
 expect(nodes.find(node=>node.id==='gesture_settings_long')?.interaction.enabled).toBe(true);
});
