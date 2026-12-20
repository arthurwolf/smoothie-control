import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from '@smoothie-control/contracts';
import {decode_screen,select_root} from '../index';
import {Driver,config,encode,frame,required,screen} from './runtime_helpers';
/** Exercise the real utility template through public content and input events. */
it('opens authored context with origin help and executes reset against the origin input',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 driver.load(screen('edit',[{id:'amount',kind:'number_input',value:5,min:0,max:20,step:1,a11y:{label:'Travel',description:'Travel distance in mm'}}],{initial_focus:'amount'}));
 driver.send({kind:'input',event:{kind:'adjust',delta:3,source:'button',timestamp:driver.now+1,repeat:false}});
 const read=driver.send({kind:'gesture_action',action:{kind:'context_menu'}}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No context read');
 expect(read.path).toBe('shared/gestures-v1/context.yaml');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/context.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});
 expect(frame(opened).nodes.find(node=>node.id==='context_title')?.text).toBe('Travel');
 const list=frame(opened).nodes.find(node=>node.kind==='list');expect(list?.list_items?.some(item=>item.key==='reset_default')).toBe(true);
 const reset=driver.send({kind:'gesture_action',action:{kind:'reset_default'}});
 expect(driver.runtime.get_snapshot().screen_path).toBe('edit.yaml');
 expect(frame(reset).nodes.find(node=>node.id==='amount')?.value).toBe(5);
 expect(driver.runtime.get_snapshot().focus_id).toBe('amount');
 expect(reset.some(effect=>effect.kind==='machine_request')).toBe(false);
});
it('rejects an invalid configured entry without emitting a machine request',()=>{
 const driver=new Driver();driver.load(screen('bad',[{id:'entries',kind:'list',layout:{width:200,height:100},items:[{key:'bad',text:'Bad command',value:{kind:'machine_request'}}],events:{activate:[{kind:'invoke_entry'}],change:[{kind:'invoke_entry'}]}}],{initial_focus:'entries'}));
 driver.send({kind:'gesture_action',action:{kind:'first'}});
 const result=driver.runtime.dispatch({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false},now_ms:driver.now+1});
 // The engine rejects the malformed entry while validating it, before any action runs.
 expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe('invalid_content');
});
it('offers a YAML reorder action for ordered child groups and omits it for a numeric control',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 driver.load(screen('menu',[{id:'entries',kind:'list',layout:{width:200,height:100},items:[{key:'first',text:'First'},{key:'second',text:'Second'}]}],{initial_focus:'entries'}));
 const read=driver.send({kind:'gesture_action',action:{kind:'context_menu'}}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No context read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/context.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});
 const list=frame(opened).nodes.find(node=>node.kind==='list');expect(list?.list_items?.some(item=>item.key==='reorder')).toBe(true);
 const numeric=new Driver({registry:COMPONENT_REGISTRY});numeric.load(screen('numeric',[{id:'amount',kind:'number_input',value:3,layout:{width:120,height:40}}],{initial_focus:'amount'}));
 const numeric_read=numeric.send({kind:'gesture_action',action:{kind:'context_menu'}}).find(effect=>effect.kind==='read_content');if(!numeric_read||numeric_read.kind!=='read_content')throw Error('No numeric context read');
 const numeric_opened=numeric.send({kind:'content_loaded',key:numeric_read.key,path:numeric_read.path,bytes});
 const numeric_list=frame(numeric_opened).nodes.find(node=>node.kind==='list');expect(numeric_list?.list_items?.some(item=>item.key==='reorder')).toBe(false);
});
it('reorders an authored list in the YAML utility and emits one screen-edit transaction on Save',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:256,height:144}});
 driver.load(screen('menu',[{id:'entries',kind:'list',layout:{width:220,height:120},items:[{key:'first',text:'First'},{key:'second',text:'Second'}]}],{initial_focus:'entries'}));
 const load_template=async(path:string,effects:readonly import('@smoothie-control/contracts').CoreEffect[])=>{
  const read=effects.find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error(`No content read for ${path}: ${JSON.stringify(effects)}`);
  const bytes=new Uint8Array(await Bun.file(new URL(`../../../../examples/shared-screens/gestures-v1/${path}`,import.meta.url)).arrayBuffer());
  return driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});
 };
 let effects=await load_template('context.yaml',driver.send({kind:'gesture_action',action:{kind:'context_menu'}}));
 const focus=(node_id:string)=>driver.send({kind:'input',event:{kind:'focus',node_id,source:'button',timestamp:driver.now+1,repeat:false}});
 const select=(node_id:string,item_key:string):readonly import('@smoothie-control/contracts').CoreEffect[]=>driver.send({kind:'input',event:{kind:'select_item',node_id,item_key,source:'button',timestamp:driver.now+1,repeat:false}});
 const activate=()=>driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}});
 focus('context_entries');effects=select('context_entries','reorder');effects=await load_template('reorder.yaml',effects);
 const ordered=()=>frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.map(item=>item.key);
 const position=()=>frame(effects).nodes.find(node=>node.id==='reorder_position');
 expect(ordered()).toEqual(['first','second']);
 expect(position()?.text).toBe('Position 1 of 2');
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.bounds.height).toBeGreaterThan(0);
 focus('reorder_entries');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_entries');effects=select('reorder_entries','second');
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.[1]?.text).toContain('● Second');
 expect(position()?.text).toBe('Position 2 of 2');
 focus('reorder_move_up');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_move_up');effects=activate();
 expect(ordered()).toEqual(['second','first']);
 expect(position()?.text).toBe('Position 1 of 2');
 expect(position()?.clip?.height).toBeGreaterThan(0);
 focus('reorder_save');effects=activate();
 const edit=effects.find(effect=>effect.kind==='screen_edit');expect(edit).toMatchObject({kind:'screen_edit',path:'menu.yaml',customization:{screen_id:'menu',node_id:'entries',change:{kind:'reorder',ids:['second','first']}}});
 expect(driver.runtime.get_snapshot().screen_path).toBe('menu.yaml');expect(effects.some(effect=>effect.kind==='machine_request')).toBe(false);
});
it('keeps the contextual entry viewport visible and focusable on compact and round screens',async()=>{
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/context.yaml',import.meta.url)).arrayBuffer());
 for(const viewport of [{...config().viewport,width:160,height:128},{...config().viewport,width:360,height:360,shape:'round' as const}]){
  const driver=new Driver({registry:COMPONENT_REGISTRY,viewport});
  driver.load(screen('menu',[{id:'entries',kind:'list',layout:{width:200,height:100},items:[{key:'first',text:'First'}]}],{initial_focus:'entries'}));
  const read=driver.send({kind:'gesture_action',action:{kind:'context_menu'}}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No context read');
  const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});
  const list=frame(opened).nodes.find(node=>node.id==='context_entries');
  expect(list?.bounds.height).toBeGreaterThan(0);expect(list?.clip?.height).toBeGreaterThan(0);
  driver.send({kind:'input',event:{kind:'focus',node_id:'context_entries',source:'button',timestamp:driver.now+1,repeat:false}});
  expect(driver.runtime.get_snapshot().focus_id).toBe('context_entries');
 }
});
it('cancels reordering without emitting a screen edit',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});driver.load(screen('menu',[{id:'entries',kind:'list',layout:{width:200,height:100},items:[{key:'a',text:'A'},{key:'b',text:'B'}]}],{initial_focus:'entries'}));
 const open=driver.send({kind:'gesture_action',action:{kind:'reorder',operation:'open'}}).find(effect=>effect.kind==='read_content');if(!open||open.kind!=='read_content')throw Error('No reorder screen read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/reorder.yaml',import.meta.url)).arrayBuffer());driver.send({kind:'content_loaded',key:open.key,path:open.path,bytes});
 driver.send({kind:'input',event:{kind:'focus',node_id:'reorder_cancel',source:'button',timestamp:driver.now+1,repeat:false}});
 const canceled=driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}});
 expect(driver.runtime.get_snapshot().screen_path).toBe('menu.yaml');expect(canceled.some(effect=>effect.kind==='screen_edit')).toBe(false);
});
it('keeps configured context macros inert until selection and restores their originating screen',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 driver.load(screen('origin',[{id:'input',kind:'number_input',value:2,layout:{width:120,height:40}},{id:'marked',kind:'value',bindings:{value:'screen.marked ?? false'}}],{initial_focus:'input',extensions:{'smoothie:gestures':{context_entries:[{key:'mark',text:'Remember this',value:{kind:'run_macro',macro_id:'mark'}},{key:'machine_controls',text:'Override',value:{kind:'home'}}],macros:{mark:[{kind:'set_state',scope:'screen',key:'marked',value:true}]}}}}));
 const read=driver.send({kind:'gesture_action',action:{kind:'context_menu'}}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No context read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/context.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});const list=frame(opened).nodes.find(node=>node.kind==='list');if(!list)throw Error('No context list');
 expect(list.interaction.enabled).toBe(true);expect(list.list_items?.filter(item=>item.key==='machine_controls').length).toBe(1);
 driver.send({kind:'input',event:{kind:'focus',node_id:list.id,source:'button',timestamp:driver.now+1,repeat:false}});
 driver.send({kind:'input',event:{kind:'select_item',node_id:list.id,item_key:'mark',source:'button',timestamp:driver.now+1,repeat:false}});
 const effects=driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}});
 expect(driver.runtime.get_snapshot().screen_path).toBe('origin.yaml');expect(frame(effects).nodes.find(node=>node.id==='marked')?.value).toBe(true);expect(effects.some(effect=>effect.kind==='machine_request')).toBe(false);
});

it('reorders sibling menu buttons from a focused button without crossing group boundaries',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 driver.load(screen('menu',[{id:'entries',kind:'container',children:[{id:'first',kind:'button',text:'First'},{id:'second',kind:'button',text:'Second'}]},{id:'other',kind:'button',text:'Outside group'}],{initial_focus:'second'}));
 const load_template=async(path:string,effects:readonly import('@smoothie-control/contracts').CoreEffect[])=>{
  const read=effects.find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error(`No content read for ${path}: ${JSON.stringify(effects)}`);
  const bytes=new Uint8Array(await Bun.file(new URL(`../../../../examples/shared-screens/gestures-v1/${path}`,import.meta.url)).arrayBuffer());
  return driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});
 };
 let effects=await load_template('context.yaml',driver.send({kind:'gesture_action',action:{kind:'context_menu'}}));
 const focus=(node_id:string)=>driver.send({kind:'input',event:{kind:'focus',node_id,source:'button',timestamp:driver.now+1,repeat:false}});
 const select=(node_id:string,item_key:string):readonly import('@smoothie-control/contracts').CoreEffect[]=>driver.send({kind:'input',event:{kind:'select_item',node_id,item_key,source:'button',timestamp:driver.now+1,repeat:false}});
 const activate=()=>driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}});
 focus('context_entries');effects=select('context_entries','reorder');effects=await load_template('reorder.yaml',effects);
 const ordered=()=>frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.map(item=>item.key);
 expect(ordered()).toEqual(['first','second']);
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.bounds.height).toBeGreaterThan(0);
 focus('reorder_entries');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_entries');effects=select('reorder_entries','second');
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.[1]?.text).toContain('● Second');
 focus('reorder_move_up');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_move_up');effects=activate();
 expect(ordered()).toEqual(['second','first']);
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.[0]?.text).toContain('from 2');
 focus('reorder_save');effects=activate();
 const edit=effects.find(effect=>effect.kind==='screen_edit');expect(edit).toMatchObject({kind:'screen_edit',path:'menu.yaml',customization:{screen_id:'menu',node_id:'entries',change:{kind:'reorder',ids:['second','first']}}});
 expect(driver.runtime.get_snapshot().screen_path).toBe('menu.yaml');expect(effects.some(effect=>effect.kind==='machine_request')).toBe(false);
});

const screen_context_action={kind:'gesture_action',action:{kind:'screen_context_menu'}} as const;
async function context_asset(path:string):Promise<Uint8Array>{
 return new Uint8Array(await Bun.file(new URL(`../../../../examples/shared-screens/gestures-v1/${path}`,import.meta.url)).arrayBuffer());
}

it('ignores screen context under a modal and retires stale menu loads on interface change',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 driver.load(screen('origin',[{id:'open',kind:'button',text:'Open dialog',events:{activate:[{
  kind:'show_dialog',dialog:{id:'question',text:'Fixture',cancelable:true,choices:[{id:'ok',label:'Accept'}]},
 }]}}],{initial_focus:'open'}));
 const press=(kind:'activate'|'back')=>driver.send({kind:'input',event:{kind,source:'button',timestamp:driver.now+1,repeat:false}});
 expect(press('activate').some(effect=>effect.kind==='platform_dialog')).toBe(true);
 expect(driver.send(screen_context_action).some(effect=>effect.kind==='read_content')).toBe(false);
 press('back');
 const menu=driver.send(screen_context_action).find(effect=>effect.kind==='read_content');
 if(!menu)throw Error('Expected menu load');
 expect(driver.send(screen_context_action).some(effect=>effect.kind==='read_content')).toBe(false);
 const replacement=driver.send({kind:'start',interface_id:'replacement',entry_screen:'other.yaml'});
 const read=replacement.find(effect=>effect.kind==='read_content');if(!read)throw Error('Expected replacement read');
 expect(replacement.some(effect=>effect.kind==='cancel'&&effect.key.request_id===menu.key.request_id)).toBe(true);
 driver.send({kind:'content_loaded',key:menu.key,path:menu.path,bytes:await context_asset('screen-context.yaml')});
 driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes:encode(JSON.stringify(screen('other')))});
 expect(driver.runtime.get_snapshot().screen_id).toBe('other');
});

it('keeps an uncommitted value and focus when returning from screen-wide Machine status',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 const origin=screen('origin',[
  {id:'amount',kind:'number_input',value:5,min:0,max:20,step:1,layout:{height:40,shrink:0}},
  {id:'details',kind:'text',text:'Scroll fixture',layout:{height:270,shrink:0}},
 ],{initial_focus:'amount'});
 const initial=frame(driver.load({...origin,root:{...origin.root,layout:{height:120,overflow:'scroll'}}}));
 const scrolled=driver.send({kind:'input',event:{kind:'scroll',node_id:'amount',dx:0,dy:20,source:'touch',timestamp:driver.now+1,repeat:false}});
 const detail_y=frame(scrolled).nodes.find(node=>node.id==='details')?.bounds.y;
 expect(detail_y??Infinity).toBeLessThan(initial.nodes.find(node=>node.id==='details')?.bounds.y??0);
 const adjusted=driver.send({kind:'input',event:{kind:'adjust',delta:3,source:'button',timestamp:driver.now+1,repeat:false}});
 expect(frame(adjusted).nodes.find(node=>node.id==='amount')?.value).toBe(8);
 const menu=driver.send(screen_context_action).find(effect=>effect.kind==='read_content');if(!menu)throw Error('Expected menu load');
 driver.send({kind:'content_loaded',key:menu.key,path:menu.path,bytes:await context_asset('screen-context.yaml')});
 const status=driver.send({kind:'input',event:{kind:'select_item',node_id:'screen_context_entries',item_key:'machine_status',source:'button',timestamp:driver.now+1,repeat:false}}).find(effect=>effect.kind==='read_content');
 if(!status)throw Error('Expected machine status load');
 const opened=driver.send({kind:'content_loaded',key:status.key,path:status.path,bytes:await context_asset('machine-status.yaml')});
 expect(opened.some(effect=>effect.kind==='machine_request')).toBe(false);
 const updated=driver.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Alarm',timestamp:driver.now,
  capabilities:{},axes:{},outputs:{},temperatures:{},job:{state:'running',path:'test.nc'},alarms:[{code:'A',message:'Fixture alarm'}]}});
 expect(frame(updated).nodes.some(node=>node.id==='~alarm.panel')).toBe(true);
 const cleared=driver.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:driver.now,
  capabilities:{},axes:{},outputs:{},temperatures:{},job:{state:'running',path:'test.nc'},alarms:[{code:'A',message:'Fixture alarm'}]}});
 expect(frame(cleared).nodes.find(node=>node.id==='machine_status_alarm')?.text).toBe('Fixture alarm');
 expect(frame(cleared).nodes.find(node=>node.id==='machine_status_job')?.text).toBe('Job: test.nc');
 const restored=driver.send({kind:'input',event:{kind:'back',source:'button',timestamp:driver.now+1,repeat:false}});
 expect(frame(restored).nodes.find(node=>node.id==='amount')?.value).toBe(8);
 expect(driver.runtime.get_snapshot().focus_id).toBe('amount');
 expect(frame(restored).nodes.find(node=>node.id==='details')?.bounds.y).toBe(detail_y);
});

it('opens a read-only shortcut and resolves Home to the interface entry screen',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});
 driver.load(screen('home'),'interface/home.yaml');
 driver.load(screen('origin',[],{extensions:{'smoothie:gestures':{screen_shortcut:{label:'Details',path:'interface/details.yaml'}}}}),'interface/origin.yaml');
 const open_menu=async()=>{
  const read=driver.send(screen_context_action).find(effect=>effect.kind==='read_content');
  if(!read)throw Error('Expected menu load');
  const effects=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes:await context_asset('screen-context.yaml')});
  expect(frame(effects).nodes.find(node=>node.id==='screen_context_entries')?.list_items?.map(row=>row.text)).toEqual(['Home','Machine status','Details']);
 };
 const select=(item_key:string)=>driver.send({kind:'input',event:{kind:'select_item',node_id:'screen_context_entries',item_key,source:'button',timestamp:driver.now+1,repeat:false}}).find(effect=>effect.kind==='read_content');
 await open_menu();
 const missing=select('shortcut');if(!missing)throw Error('Expected shortcut load');
 driver.send({kind:'content_failed',key:missing.key,error:{code:'missing_content',message:'Test fixture absent',retryable:false}});
 expect(driver.runtime.get_snapshot().screen_id).toBe('screen_context');
 const unsafe=select('shortcut');if(!unsafe)throw Error('Expected shortcut retry');
 const danger=screen('details',[{id:'danger',kind:'button',text:'Start',events:{activate:[{kind:'machine_request',intent:{kind:'job_start'}}]}}]);
 const blocked=driver.send({kind:'content_loaded',key:unsafe.key,path:unsafe.path,bytes:encode(JSON.stringify({...danger,frame:'none'}))});
 expect(blocked.some(effect=>effect.kind==='machine_request')).toBe(false);
 expect(driver.runtime.get_snapshot().screen_id).toBe('screen_context');
 const details=select('shortcut');if(!details)throw Error('Expected shortcut load');
 expect(details.path).toBe('interface/details.yaml');
 const loaded=driver.send({kind:'content_loaded',key:details.key,path:details.path,bytes:encode(JSON.stringify({...screen('details'),frame:'none'}))});
 expect(loaded.some(effect=>effect.kind==='machine_request')).toBe(false);
 expect(driver.runtime.get_snapshot().screen_id).toBe('details');
 driver.send({kind:'input',event:{kind:'back',source:'button',timestamp:driver.now+1,repeat:false}});
 expect(driver.runtime.get_snapshot().screen_id).toBe('origin');
 await open_menu();
 expect(select('home')?.path).toBe('interface/home.yaml');
});

it('hands the current screen and its resolved parameters to the configured AI editor', async () => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {screen_ai_edit: true}});
 driver.load(screen('axis', [{id: 'label', kind: 'text', text: 'Axis'}], {
  parameters: {axis: {values: ['X', 'Z'], default: 'Z'}},
 }));
 const original = driver.runtime.get_snapshot();
 const read = driver.send({kind: 'gesture_action', action: {kind: 'screen_context_menu'}})
  .find(effect => effect.kind === 'read_content');
 if (!read) throw new Error('Missing context menu content read');
 const bytes = new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/screen-context.yaml', import.meta.url)).arrayBuffer());
 const opened = driver.send({kind: 'content_loaded', key: read.key, path: read.path, bytes});
 expect(frame(opened).nodes.find(node => node.id === 'screen_context_entries')?.list_items?.map(item => item.key))
  .toEqual(['home', 'machine_status', 'ai_edit']);
 const selected = driver.send({kind: 'input', event: {
  kind: 'select_item', node_id: 'screen_context_entries', item_key: 'ai_edit',
  source: 'button', timestamp: driver.now+1, repeat: false,
 }});
 const edit = selected.find(effect => effect.kind === 'open_screen_ai_editor');
 expect(edit?.screen_instance_id).toBe(original.screen_instance_id);
 expect(edit?.path).toBe(original.screen_path);
 expect(edit?.content_sha256).toMatch(/^[a-f0-9]{64}$/);
 expect(edit?.parameters).toEqual({axis: 'Z'});
 expect(driver.runtime.get_snapshot().screen_instance_id).toBe(original.screen_instance_id);
});

it('passes authored screen arguments to the host before loading the destination',()=>{
 const driver=new Driver();
 driver.load(screen('home',[{id:'open_x',kind:'button',text:'X axis',events:{
  activate:[{kind:'navigate',target:'axis.yaml',mode:'push',arguments:{axis:'X'}}],
 }}],{initial_focus:'open_x'}));
 const effects=driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}});
 const read=effects.find(effect=>effect.kind==='read_content');
 expect(read).toMatchObject({path:'axis.yaml',screen_arguments:{axis:'X'}});
});

it('forwards an originating axis and rejects an evaluated value outside the destination domain', () => {
 const driver = new Driver();
 driver.load(screen('origin', [
  {id:'open', kind:'button', text:'Open', events:{activate:[{
   kind:'navigate', target:'destination.yaml', mode:'replace',
   arguments:{axis:{expr:'parameters.axis'}, mode:'fine'},
  }]}},
 ], {initial_focus:'open', parameters:{axis:{values:['X','Z'],default:'Z'}}}));
 try {
  const origin = driver.runtime.get_snapshot();
  const activate = () => driver.send({kind:'input',event:{
   kind:'activate',source:'button',timestamp:driver.now+1,repeat:false,
  }}).find(effect=>effect.kind==='read_content');
  const destination = screen('destination', [
   {id:'axis',kind:'text',bindings:{text:'parameters.axis'}},
  ], {parameters:{axis:{values:['X'],default:'X'},mode:{values:['fine'],default:'fine'}}});
  const rejected = activate();
  if (!rejected) throw Error('Missing navigation read');
  expect(rejected.screen_arguments).toEqual({axis:'Z',mode:'fine'});
  driver.send({kind:'content_loaded',key:rejected.key,path:rejected.path,bytes:encode(JSON.stringify(destination))});
  expect(driver.runtime.get_snapshot()).toMatchObject({
   screen_instance_id:origin.screen_instance_id,
   stack_depth:origin.stack_depth,
  });
  const allowed = {...destination,parameters:{...destination.parameters,axis:{values:['X','Z'],default:'X'}}};
  const undeclared = activate();
  if (!undeclared) throw Error('Missing navigation read for an undeclared argument');
  driver.send({kind:'content_loaded',key:undeclared.key,path:undeclared.path,bytes:encode(JSON.stringify({
   ...allowed,parameters:{axis:allowed.parameters.axis},
  }))});
  expect(driver.runtime.get_snapshot()).toMatchObject({
   screen_instance_id:origin.screen_instance_id,stack_depth:origin.stack_depth,
  });
  const accepted = activate();
  if (!accepted) throw Error('Missing retried navigation read');
  const result = frame(driver.send({
   kind:'content_loaded',key:accepted.key,path:accepted.path,bytes:encode(JSON.stringify(allowed)),
  }));
  expect(result.nodes.find(node=>node.id==='axis')?.text).toBe('Z');
  expect(driver.runtime.get_snapshot()).toMatchObject({screen_id:'destination',stack_depth:origin.stack_depth});
 } finally {
  driver.runtime.dispose();
 }
});

it('rejects malformed and over-limit navigation arguments during decode', () => {
 const malformed = {axis:{expr:'parameters.axis',extra:'unexpected'}};
 const oversized = Object.fromEntries(Array.from({length:17},(_,index)=>[
  `argument${index}`,index%2===0?'X':{expr:'parameters.axis'},
 ]));
 for (const arguments_ of [malformed,oversized]) {
  const bytes=encode(JSON.stringify({
   schema_version:'0.1',id:'origin',
   root:{id:'open',kind:'button',text:'Open',events:{activate:[
    {kind:'navigate',target:'axis.yaml',arguments:arguments_},
   ]}},
  }));
  expect(decode_screen(bytes,DEFAULT_LIMITS,'origin.yaml').ok).toBe(false);
 }
});

it('keeps the origin active when a navigation argument does not evaluate to a bounded string', () => {
 for (const expr of ['123','""','screen.absent',JSON.stringify('x'.repeat(65))]) {
  const driver=new Driver();
  try {
   driver.load(screen('origin',[
    {id:'open',kind:'button',text:'Open',events:{activate:[
     {kind:'navigate',target:'axis.yaml',mode:'push',arguments:{axis:{expr}}},
    ]}},
   ],{initial_focus:'open'}));
   const origin=driver.runtime.get_snapshot();
   const result=driver.runtime.dispatch({kind:'input',now_ms:++driver.now,event:{
    kind:'activate',source:'button',timestamp:driver.now,repeat:false,
   }});
   expect(result).toMatchObject({ok:false,error:{code:'invalid_content'}});
   expect(driver.runtime.get_snapshot()).toMatchObject({
    screen_instance_id:origin.screen_instance_id,stack_depth:origin.stack_depth,focus_id:'open',
   });
  } finally {
   driver.runtime.dispose();
  }
 }
});

it('selects the adaptive preview root for the requested parameter', () => {
 const source = screen('axis', [], {
  parameters:{axis:{values:['X','Z'],default:'Z'}},
  variants:[{priority:1,when:"parameters.axis == 'X'",root:{id:'only-x',kind:'text',text:'X'}}],
 });
 const decoded = required(decode_screen(encode(JSON.stringify(source)), DEFAULT_LIMITS, 'axis.yaml'));
 expect(select_root(decoded, config().viewport, {parameters:{axis:'X'}}).id).toBe('only-x');
 expect(select_root(decoded, config().viewport).id).toBe('root');
 expect(() => select_root(decoded, config().viewport, {parameters:{axis:'Y'}})).toThrow();
});

it('isolates drafts across versions of the same path and ignores a cancelled version read', () => {
 const driver = new Driver();
 const definition = screen('axis', [
  {id:'axis',kind:'text',bindings:{text:'parameters.axis'}},
  {id:'mode',kind:'text',bindings:{text:'parameters.mode'}},
  {id:'draft',kind:'number_input',min:0,max:100,step:1,value:10},
  {id:'open-z',kind:'button',text:'Open Z',events:{activate:[{
   kind:'navigate',target:'axis.yaml',mode:'push',arguments:{axis:'Z'},
  }]}},
  {id:'coarse',kind:'button',text:'Coarse',events:{activate:[{
   kind:'navigate',target:'axis.yaml',mode:'replace',
   arguments:{axis:{expr:'parameters.axis'},mode:'coarse'},
  }]}},
  {id:'scroller',kind:'container',layout:{direction:'column',height:65,overflow:'scroll'},children:[
   {id:'top',kind:'text',text:'Top',layout:{height:40,shrink:0}},
   {id:'middle',kind:'text',text:'Middle',layout:{height:40,shrink:0}},
   {id:'bottom',kind:'text',text:'Bottom',layout:{height:40,shrink:0}},
  ]},
 ], {initial_focus:'open-z', parameters:{
  axis:{values:['X','Z'],default:'X'},mode:{values:['fine','coarse'],default:'fine'},
 }});
 const focus = (node_id: string) => driver.send({kind:'input',event:{
  kind:'focus',node_id,source:'button',timestamp:driver.now+1,repeat:false,
 }});
 const input = (kind:'activate'|'back') => driver.send({kind:'input',event:{
  kind,source:'button',timestamp:driver.now+1,repeat:false,
 }});
 const adjust = (delta: number) => {
  focus('draft');
  return driver.send({kind:'input',event:{kind:'adjust',delta,source:'button',timestamp:driver.now+1,repeat:false}});
 };
 const open_z = () => {
  focus('open-z');
  const read = input('activate').find(effect=>effect.kind==='read_content');
  if (!read) throw Error('Missing Z content read');
  expect(read.screen_arguments).toEqual({axis:'Z'});
  return () => driver.send({
   kind:'content_loaded',key:read.key,path:read.path,bytes:encode(JSON.stringify(definition)),
  });
 };
 const draft = (effects: ReturnType<Driver['send']>) => frame(effects).nodes.find(node=>node.id==='draft')?.value;
 const middle_y = (effects: ReturnType<Driver['send']>) => frame(effects).nodes.find(node=>node.id==='middle')?.bounds.y;
 const scroll = (dy:number) => driver.send({kind:'input',event:{
  kind:'scroll',node_id:'scroller',dx:0,dy,source:'pointer',timestamp:driver.now+1,repeat:false,
 }});
 try {
  const base = driver.load(definition);
  const origin = driver.runtime.get_snapshot();
  expect(draft(adjust(4))).toBe(14);
  const x_scroll = middle_y(scroll(20));
  expect(x_scroll).toBeDefined();
  expect(x_scroll).not.toBe(middle_y(base));
  const late = open_z();
  expect(driver.runtime.dispatch({kind:'input',now_ms:++driver.now,event:{
   kind:'activate',source:'button',timestamp:driver.now,repeat:false,
  }})).toMatchObject({ok:false,error:{code:'navigation_busy'}});
  input('back');
  const pending = open_z();
  expect(late().some(effect=>effect.kind==='render'||effect.kind==='machine_request')).toBe(false);
  expect(driver.runtime.get_snapshot().screen_instance_id).toBe(origin.screen_instance_id);
  const z = pending();
  expect(frame(z).nodes.find(node=>node.id==='axis')?.text).toBe('Z');
  expect(draft(z)).toBe(10);
  expect(middle_y(z)).toBe(middle_y(base));
  const activated = driver.runtime.get_snapshot();
  expect(pending().some(effect=>effect.kind==='render'||effect.kind==='machine_request')).toBe(false);
  expect(driver.runtime.get_snapshot().screen_instance_id).toBe(activated.screen_instance_id);
  expect(draft(adjust(9))).toBe(19);
  expect(middle_y(scroll(40))).not.toBe(x_scroll);
  focus('coarse');
  const coarse = input('activate').find(effect=>effect.kind==='read_content');
  if (!coarse) throw Error('Missing coarse content read');
  expect(coarse.screen_arguments).toEqual({axis:'Z',mode:'coarse'});
  const replaced = frame(driver.send({
   kind:'content_loaded',key:coarse.key,path:coarse.path,bytes:encode(JSON.stringify(definition)),
  }));
  expect(replaced.nodes.find(node=>node.id==='axis')?.text).toBe('Z');
  expect(replaced.nodes.find(node=>node.id==='mode')?.text).toBe('coarse');
  expect(driver.runtime.get_snapshot().stack_depth).toBe(activated.stack_depth);
  const restored = input('back');
  expect(frame(restored).nodes.find(node=>node.id==='axis')?.text).toBe('X');
  expect(draft(restored)).toBe(14);
  expect(middle_y(restored)).toBe(x_scroll);
  expect(frame(restored).focus_id).toBe('open-z');
  expect(driver.runtime.get_snapshot().screen_instance_id).toBe(origin.screen_instance_id);
 } finally {
  driver.runtime.dispose();
 }
});

it('preserves the origin parameter, focus, scroll and draft through context entry and AI reload',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,capabilities:{screen_ai_edit:true}});
 const original=screen('axis',[
  {id:'edit',kind:'text_input',value:'saved'},
  {id:'scroller',kind:'container',layout:{direction:'column',height:65,overflow:'scroll'},children:[
   {id:'top',kind:'text',text:'Top',layout:{height:40,shrink:0}},
   {id:'middle',kind:'text',text:'Middle',layout:{height:40,shrink:0}},
   {id:'bottom',kind:'text',text:'Bottom',layout:{height:40,shrink:0}},
  ]},
 ],{
  initial_focus:'edit',parameters:{axis:{values:['X','Y','Z'],default:'Z'}},
 });
 const initial=frame(driver.load(original));
 driver.send({kind:'input',event:{kind:'text',source:'keyboard',timestamp:driver.now+1,repeat:false,text:'draft',edit_mode:'replace'}});
 const scrolled=frame(driver.send({kind:'input',event:{
  kind:'scroll',node_id:'scroller',dx:0,dy:20,source:'pointer',timestamp:driver.now+1,repeat:false,
 }}));
 const middle_y=(scene:ReturnType<typeof frame>)=>scene.nodes.find(node=>node.id==='middle')?.bounds.y;
 expect(middle_y(scrolled)).toBeDefined();
 expect(middle_y(scrolled)).not.toBe(middle_y(initial));
 const before=driver.runtime.get_snapshot();
 if(before.screen_instance_id===undefined)throw Error('No active screen');
 const menu=driver.send(screen_context_action).find(effect=>effect.kind==='read_content');
 if(!menu)throw Error('Missing context menu read');
 const menu_bytes=new Uint8Array(await Bun.file('examples/shared-screens/gestures-v1/screen-context.yaml').arrayBuffer());
 driver.send({kind:'content_loaded',key:menu.key,path:menu.path,bytes:menu_bytes});
 const selected=driver.send({kind:'input',event:{
  kind:'select_item',node_id:'screen_context_entries',item_key:'ai_edit',source:'button',timestamp:driver.now+1,repeat:false,
 }});
 expect(selected.some(effect=>effect.kind==='open_screen_ai_editor')).toBe(true);
 const returned=frame(selected);
 expect(returned.focus_id).toBe('edit');
 expect(returned.nodes.find(node=>node.id==='edit')?.value).toBe('draft');
 expect(middle_y(returned)).toBe(middle_y(scrolled));
 const effects=driver.send({kind:'reload_edited_screen',session_id:before.session_id,screen_instance_id:before.screen_instance_id});
 const read=effects.find(effect=>effect.kind==='read_content');
 if(!read)throw Error('Missing persistent reload read');
 expect(read.screen_arguments).toEqual({axis:'Z'});
 const updated={...original,root:{...original.root,children:[...original.root.children??[],{
  id:'readout',kind:'text',bindings:{text:'parameters.axis'},
 }]}};
 const output=frame(driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes:encode(JSON.stringify(updated))}));
 expect(output.nodes.find(node=>node.id==='readout')?.text).toBe('Z');
 expect(output.nodes.find(node=>node.id==='edit')?.value).toBe('draft');
 expect(middle_y(output)).toBe(middle_y(scrolled));
 const after=driver.runtime.get_snapshot();
 expect(after.screen_instance_id).toBe(before.screen_instance_id);
 expect(after.focus_id).toBe('edit');
});
