import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY} from '@smoothie-control/contracts';
import {Driver,config,encode,frame,screen} from './runtime_helpers';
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
 const driver=new Driver({registry:COMPONENT_REGISTRY});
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
 expect(ordered()).toEqual(['first','second']);
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.bounds.height).toBeGreaterThan(0);
 focus('reorder_entries');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_entries');effects=select('reorder_entries','second');
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.[1]?.text).toContain('● Second');
 focus('reorder_move_up');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_move_up');effects=activate();
 expect(ordered()).toEqual(['second','first']);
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
 expect(frame(updated).nodes.find(node=>node.id==='machine_status_alarm')?.text).toBe('Fixture alarm');
 expect(frame(updated).nodes.find(node=>node.id==='machine_status_job')?.text).toBe('Job: test.nc');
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
