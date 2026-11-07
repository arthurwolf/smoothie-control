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
 expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe('action_unavailable');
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
 const activate=(node_id:string)=>driver.send({kind:'input',event:{kind:'activate',node_id,source:'button',timestamp:driver.now+1,repeat:false}});
 focus('context_entries');effects=select('context_entries','reorder');effects=await load_template('reorder.yaml',effects);
 const ordered=()=>frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.map(item=>item.key);
 expect(ordered()).toEqual(['first','second']);
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.bounds.height).toBeGreaterThan(0);
 focus('reorder_entries');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_entries');effects=select('reorder_entries','second');
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.[1]?.text).toContain('● Second');
 focus('reorder_move_up');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_move_up');effects=activate('reorder_move_up');
 expect(ordered()).toEqual(['second','first']);
 focus('reorder_save');effects=activate('reorder_save');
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
 const activate=(node_id:string)=>driver.send({kind:'input',event:{kind:'activate',node_id,source:'button',timestamp:driver.now+1,repeat:false}});
 focus('context_entries');effects=select('context_entries','reorder');effects=await load_template('reorder.yaml',effects);
 const ordered=()=>frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.map(item=>item.key);
 expect(ordered()).toEqual(['first','second']);
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.bounds.height).toBeGreaterThan(0);
 focus('reorder_entries');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_entries');effects=select('reorder_entries','second');
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.[1]?.text).toContain('● Second');
 focus('reorder_move_up');expect(driver.runtime.get_snapshot().focus_id).toBe('reorder_move_up');effects=activate('reorder_move_up');
 expect(ordered()).toEqual(['second','first']);
 expect(frame(effects).nodes.find(node=>node.id==='reorder_entries')?.list_items?.[0]?.text).toContain('from 2');
 focus('reorder_save');effects=activate('reorder_save');
 const edit=effects.find(effect=>effect.kind==='screen_edit');expect(edit).toMatchObject({kind:'screen_edit',path:'menu.yaml',customization:{screen_id:'menu',node_id:'entries',change:{kind:'reorder',ids:['second','first']}}});
 expect(driver.runtime.get_snapshot().screen_path).toBe('menu.yaml');expect(effects.some(effect=>effect.kind==='machine_request')).toBe(false);
});
