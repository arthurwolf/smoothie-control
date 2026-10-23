import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY} from '@smoothie-control/contracts';
import {Driver,encode,frame,screen} from './runtime_helpers';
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
