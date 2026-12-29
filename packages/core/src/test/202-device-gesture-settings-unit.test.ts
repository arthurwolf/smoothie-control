// Ours
import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY,type CoreEffect} from '@smoothie-control/contracts';
import {config,Driver,frame,screen} from './runtime_helpers';

it.each([[256,144,'compact-15'],[480,480,'compact-15']] as const)(
 'shows gesture availability and motion state and restores the opener at %i × %i',async(width,height,opener)=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height}});
 try {
  driver.load(screen('origin'));
  driver.send({kind:'host_root_changed',root:'settings',value:{available:true,display:{reduced_motion:false}},rejected:[]});
  let effects=driver.send({kind:'navigate',target:'settings.yaml',mode:'push'});
  /** Follow the actual route through the fixture host. */
  async function load(path:string,source:string):Promise<void>{
   const read=effects.find(effect=>effect.kind==='read_content');
   if(!read)throw Error('Missing read for '+path);
   expect(read.path).toBe(path);
   const bytes=await Bun.file(new URL('../../../../'+source,import.meta.url)).bytes();
   effects=driver.send({kind:'content_loaded',key:read.key,path,bytes});
  }
  /** Replay the normalized keyboard events from the browser adapter. */
  function key(key:'Enter'|'ArrowDown'|'Escape'):void{
   const base={source:'keyboard',timestamp:driver.now+1,repeat:false} as const;
   effects=driver.send({kind:'input',event:key==='ArrowDown' ? {...base,kind:'focus_move',direction:'down'}
    : {...base,kind:key==='Enter'?'activate':'back'}});
   expect(effects.some(effect=>effect.kind==='machine_request')).toBe(false);
  }
  /** Check complete bounds, including the portion nearest the footer. */
  function visible(id:string):void{
   const node=frame(effects).nodes.find(item=>item.id===id);
   expect(node?.clip.height).toBeGreaterThan(0);
   expect(node?.clip).toEqual(node?.bounds);
  }
  await load('settings.yaml','demos/3d-printer/settings.yaml');
  effects=driver.send({kind:'input',event:{kind:'focus',node_id:opener,source:'keyboard',timestamp:driver.now+1,repeat:false}});
  visible(opener);
  key('Enter');
  await load('shared/gestures-v1/settings.yaml','examples/shared-screens/gestures-v1/settings.yaml');
  visible('gesture_settings_status');
  visible('gesture_settings_inputs');
  expect(frame(effects).nodes.find(n=>n.id==='gesture_settings_status')?.text).toBe('Gestures unavailable');
  key('ArrowDown');
  expect(frame(effects).focus_id?.startsWith('gesture_settings_inputs')).toBe(true);
  key('ArrowDown');
  expect(frame(effects).focus_id).toBe('gesture_settings_reduced_motion.hit');
  for(const on of [false,true]){
   visible('gesture_settings_motion_state');
   visible('gesture_settings_reduced_motion.hit');
   expect(frame(effects).nodes.find(n=>n.id==='gesture_settings_motion_state')?.text).toBe(on?'On':'Off');
   key('Enter');
   expect(effects.filter(effect=>effect.kind==='setting_write')).toEqual([{kind:'setting_write',key:'display.reduced_motion',value:!on}]);
  }
  key('Escape');
  expect(frame(effects).focus_id).toBe(opener);
  visible(opener);
 } finally {driver.runtime.dispose();}
});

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

it('should retire the Pi keyboard gesture test when its keyboard disappears', async () => {
    const {driver} = await open_settings();
    try {
        const node_id = "gesture_settings_test";
        driver.send({kind: "input", event: {kind: "focus", node_id, source: "keyboard", timestamp: driver.now + 1, repeat: false}});
        const effects = driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
        expect(effects.find(effect => effect.kind === "setting_write")).toMatchObject({key: "gestures.test", value: true});
        expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
        const busy = frame(driver.send({kind: "host_root_changed", root: "settings", rejected: [],
            value: {gestures: {available: true, busy: true, profile_label: "Keyboard · F2 Enter · F3 Back",
                status: "Press F2 or F3 within 15 seconds", long_ms: 650, gap_ms: 300}}}));
        expect(busy.nodes.find(node => node.id === node_id)?.interaction.enabled).toBe(false);
        const status = "Connect one keyboard with F2 and F3";
        const lost = frame(driver.send({kind: "host_root_changed", root: "settings", rejected: [],
            value: {gestures: {available: false, busy: false, status}}}));
        expect(lost.nodes.find(node => node.id === "gesture_settings_status")?.text).toBe(status);
        expect(lost.nodes.some(node => node.id === node_id)).toBe(false);
    } finally { driver.runtime.dispose(); }
});
