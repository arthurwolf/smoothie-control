import { expect, it } from 'bun:test';
import type { CoreEffect } from '@smoothie-control/contracts';
import { Driver, encode, frame, screen } from './runtime_helpers';

function finish(driver:Driver,effects:readonly CoreEffect[],id:string){
 const read=effects.find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw new Error('Missing navigation');
 return driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes:encode(JSON.stringify(screen(id)))});
}
const tuning_screen=()=>({schema_version:'0.1' as const,id:'tuning',initial_focus:'feed_rate',root:{id:'root',kind:'container' as const,layout:{width:240,height:120},children:[{id:'feed_rate',kind:'number_input' as const,a11y:{label:'Feed rate'},value:120,step:1,layout:{width:200,height:48}}]}});
it('home resolves the active entry and previous-screen repeatedly alternates',()=>{
 const driver=new Driver();driver.load(screen('home'), 'interface/start.yaml');driver.load(screen('a'));driver.load(screen('b'));
 finish(driver,driver.send({kind:'gesture_action',action:{kind:'previous_screen'}}),'a');
 expect(driver.runtime.get_snapshot().screen_path).toBe('a.yaml');
 finish(driver,driver.send({kind:'gesture_action',action:{kind:'previous_screen'}}),'b');
 expect(driver.runtime.get_snapshot().screen_path).toBe('b.yaml');
 finish(driver,driver.send({kind:'gesture_action',action:{kind:'home'}}),'home');
 expect(driver.runtime.get_snapshot().screen_path).toBe('interface/start.yaml');
});
it('history Back restores the original screen state and context does not pollute previous',()=>{
 const driver=new Driver();driver.load(screen('home'));const original=frame(driver.load(screen('input'))).screen_instance_id;
 finish(driver,driver.send({kind:'gesture_action',action:{kind:'context_menu'}}),'context');
 driver.send({kind:'gesture_action',action:{kind:'history_back'}});
 expect(driver.runtime.get_snapshot().screen_instance_id).toBe(original);
 finish(driver,driver.send({kind:'gesture_action',action:{kind:'previous_screen'}}),'home');
 expect(driver.runtime.get_snapshot().screen_path).toBe('home.yaml');
});
it('parent requires authored hierarchy, never a guessed directory or arbitrary visited edge',()=>{
 const driver=new Driver();driver.load(screen('home'));driver.load(screen('input'), 'deep/input.yaml');
 const unavailable=driver.send({kind:'gesture_action',action:{kind:'parent',levels:1}});
 expect(unavailable.some(effect=>effect.kind==='diagnostic'&&effect.error.code==='action_unavailable')).toBe(true);
 expect(driver.runtime.get_snapshot().screen_path).toBe('deep/input.yaml');
});
it('runs only named authored macros through normal actions and cycles brightness through setting effects',()=>{
 const driver=new Driver();driver.load(screen('home',[],{extensions:{'smoothie:gestures':{macros:{quiet:[{kind:'set_setting',key:'sound.enabled',value:false}]}}}}));
 const effects=driver.send({kind:'gesture_action',action:{kind:'run_macro',macro_id:'quiet'}});
 expect(effects).toContainEqual({kind:'setting_write',key:'sound.enabled',value:false});
 const missing=driver.send({kind:'gesture_action',action:{kind:'run_macro',macro_id:'absent'}});
 expect(missing.some(effect=>effect.kind==='diagnostic'&&effect.error.code==='action_unavailable')).toBe(true);
 driver.send({kind:'host_root_changed',root:'settings',value:{display:{brightness:40}}});
 expect(driver.send({kind:'gesture_action',action:{kind:'brightness_presets',values:[20,40,80]}})).toContainEqual({kind:'setting_write',key:'display.brightness',value:80});
});
it('first and last operate inside the focused list and root Back reports unavailability',()=>{
 const driver=new Driver();driver.load(screen('home',[{id:'choices',kind:'list',layout:{width:200,height:100},items:[{key:'a',text:'A'},{key:'b',text:'B'}]}]));
 driver.send({kind:'input',event:{kind:'focus',node_id:'choices',timestamp:0,source:'button',repeat:false}});
 const last=frame(driver.send({kind:'gesture_action',action:{kind:'last'}}));
 expect(last.nodes.find(node=>node.id==='choices')?.selected_key).toBe('b');
 const first=frame(driver.send({kind:'gesture_action',action:{kind:'first'}}));
 expect(first.nodes.find(node=>node.id==='choices')?.selected_key).toBe('a');
 expect(driver.send({kind:'gesture_action',action:{kind:'history_back'}}).some(effect=>effect.kind==='diagnostic'&&effect.error.code==='action_unavailable')).toBe(true);
});
it('persists a selected numeric input increment against the latest same-package revision',()=>{
 const driver=new Driver();driver.load(tuning_screen(),'screens/tuning.yaml');
 driver.send({kind:'input',event:{kind:'focus',node_id:'feed_rate',timestamp:driver.now+1,source:'button',repeat:false}});
 expect(driver.runtime.get_snapshot().focus_id).toBe('feed_rate');
 const effects=driver.send({kind:'gesture_action',action:{kind:'increment',value:5}});
 const edit=effects.find(effect=>effect.kind==='screen_edit');
 expect(edit).toMatchObject({kind:'screen_edit',base_revision:'fixture-revision',path:'screens/tuning.yaml',customization:{screen_id:'tuning',node_id:'feed_rate',change:{kind:'increment',step:5}}});
 expect(edit&&'key'in edit&&edit.key.request_id).toBeGreaterThan(0);
 if(!edit||edit.kind!=='screen_edit')return;
 const completion=driver.send({kind:'screen_edit_completed',key:edit.key,result:{ok:true,value:{revision:'fixture-revision-edited',base_revision:'fixture-revision',previous_revision:'fixture-revision',path:'screens/tuning.yaml',bytes:new Uint8Array(),changed:true}}});
 expect(completion.find(effect=>effect.kind==='read_content')).toMatchObject({kind:'read_content',path:'screens/tuning.yaml',package_revision:'fixture-revision-edited'});
});
it('rejects an edit commit if the selected revision moved after the service read it',()=>{
 const driver=new Driver();driver.load(tuning_screen(),'screens/tuning.yaml');
 driver.send({kind:'input',event:{kind:'focus',node_id:'feed_rate',timestamp:driver.now+1,source:'button',repeat:false}});
 const edit=driver.send({kind:'gesture_action',action:{kind:'increment',value:5}}).find(effect=>effect.kind==='screen_edit');
 if(!edit||edit.kind!=='screen_edit')throw new Error('screen edit request was not emitted');
 const result=driver.runtime.dispatch({kind:'screen_edit_completed',key:edit.key,result:{ok:true,value:{revision:'edited-revision',base_revision:'fixture-revision',previous_revision:'intermediate-revision',path:'screens/tuning.yaml',bytes:new Uint8Array(),changed:true}},now_ms:driver.now+1});
 expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe('stale_completion');expect(driver.runtime.get_snapshot().package_revision).toBe('fixture-revision');
});
it('refreshes a no-op edit from a newer same-package revision without writing YAML',()=>{
 const driver=new Driver();driver.load(tuning_screen(),'screens/tuning.yaml');
 driver.send({kind:'input',event:{kind:'focus',node_id:'feed_rate',timestamp:driver.now+1,source:'button',repeat:false}});
 const edit=driver.send({kind:'gesture_action',action:{kind:'increment',value:5}}).find(effect=>effect.kind==='screen_edit');
 if(!edit||edit.kind!=='screen_edit')throw new Error('screen edit request was not emitted');
 const effects=driver.send({kind:'screen_edit_completed',key:edit.key,result:{ok:true,value:{revision:'newer-active-revision',base_revision:'fixture-revision',previous_revision:'newer-active-revision',path:'screens/tuning.yaml',bytes:new Uint8Array(),changed:false}}});
 expect(effects.find(effect=>effect.kind==='read_content')).toMatchObject({kind:'read_content',package_revision:'newer-active-revision',path:'screens/tuning.yaml'});
});
it('rejects stale screen edit completions without changing the active package revision',()=>{
 const driver=new Driver();driver.load(tuning_screen(),'screens/tuning.yaml');
 driver.send({kind:'input',event:{kind:'focus',node_id:'feed_rate',timestamp:driver.now+1,source:'button',repeat:false}});
 const edit=driver.send({kind:'gesture_action',action:{kind:'increment',value:5}}).find(effect=>effect.kind==='screen_edit');
 if(!edit||edit.kind!=='screen_edit')throw new Error('screen edit request was not emitted');
 const stale=driver.send({kind:'screen_edit_completed',key:{...edit.key,request_id:edit.key.request_id+1},result:{ok:true,value:{revision:'other-revision',base_revision:'fixture-revision',previous_revision:'fixture-revision',path:'screens/tuning.yaml',bytes:new Uint8Array(),changed:true}}});
 expect(stale.some(effect=>effect.kind==='read_content')).toBe(false);
 expect(driver.runtime.get_snapshot().package_revision).toBe('fixture-revision');
});
