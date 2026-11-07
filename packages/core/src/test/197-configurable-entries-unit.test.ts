import {expect,it} from 'bun:test';
import {DEFAULT_LIMITS} from '@smoothie-control/contracts';
import {decode_screen} from '../index';
import {Driver,encode,frame,screen} from './runtime_helpers';
const entries=[{key:'home',text:'Home',value:{kind:'home'}},{key:'help',text:'Special presses',value:{kind:'gesture_help'}}];
it('renders configured entries and uses that same list for keyboard selection',()=>{
 const driver=new Driver();const loaded=driver.load(screen('favorites',[{id:'entries',kind:'list',layout:{width:200,height:100},bindings:{items:'session.entries'}}],{initial_focus:'entries',session_defaults:{entries}}));
 expect(frame(loaded).nodes.find(node=>node.id==='entries')?.list_items).toEqual(entries);
 const changed=driver.send({kind:'gesture_action',action:{kind:'last'}});
 expect(frame(changed).nodes.find(node=>node.id==='entries')?.selected_key).toBe('help');
});
it('clears and disables malformed or duplicate configured entries instead of retaining stale buttons',()=>{
 for(const invalid of [[{key:'duplicate',text:'A'},{key:'duplicate',text:'B'}],[{key:'bad',text:2}],{key:'not-an-array'}]){
  const driver=new Driver();const loaded=driver.load(screen('bad',[{id:'entries',kind:'list',layout:{width:200,height:100},items:entries,bindings:{items:'session.entries',enabled:'true'}}],{session_defaults:{entries:invalid}}));
  const list=frame(loaded).nodes.find(node=>node.id==='entries');expect(list?.list_items).toEqual([]);expect(list?.interaction.enabled).toBe(false);expect(list?.interaction.unknown).toBe(true);
 }
});
it('only accepts configurable entry bindings on list primitives',()=>{
 const result=decode_screen(encode(JSON.stringify(screen('bad',[{id:'button',kind:'button',bindings:{items:'session.entries'}}]))),DEFAULT_LIMITS);expect(result.ok).toBe(false);
});
it('invokes only the selected validated configurable entry through the gesture dispatcher',()=>{
 const driver=new Driver();driver.load(screen('home'),'interface/start.yaml');
 const menu=screen('favorites',[{id:'entries',kind:'list',layout:{width:200,height:100},bindings:{items:'session.entries'},events:{activate:[{kind:'invoke_entry'}],change:[{kind:'invoke_entry'}]}}],{initial_focus:'entries',session_defaults:{entries}});
 driver.load(menu);driver.send({kind:'gesture_action',action:{kind:'first'}});
 const effects=driver.send({kind:'input',event:{kind:'activate',timestamp:driver.now+1,source:'button',repeat:false}});
 expect(effects.some(effect=>effect.kind==='read_content'&&effect.path==='interface/start.yaml')).toBe(true);
});
it('runs a configurable entry change action when its row is selected',()=>{
 const driver=new Driver();driver.load(screen('home'),'interface/start.yaml');
 const menu=screen('favorites',[{id:'entries',kind:'list',layout:{width:200,height:100},bindings:{items:'session.entries'},events:{activate:[{kind:'invoke_entry'}],change:[{kind:'invoke_entry'}]}}],{initial_focus:'entries',session_defaults:{entries}});
 driver.load(menu);
 const effects=driver.send({kind:'input',event:{kind:'select_item',node_id:'entries',item_key:'help',timestamp:driver.now,source:'button',repeat:false}});
 expect(effects.some(effect=>effect.kind==='read_content'&&effect.path==='shared/gestures-v1/gesture-help.yaml')).toBe(true);
});
it('renders the reusable configurable entry component through the ordinary registry',async()=>{
 const {COMPONENT_REGISTRY}=await import('@smoothie-control/contracts');const driver=new Driver({registry:COMPONENT_REGISTRY});
 const request=driver.send({kind:'start',package_revision:'fixture',entry_screen:'favorites.yaml'}).find(effect=>effect.kind==='read_content');if(!request||request.kind!=='read_content')throw Error('No content request');
 const effects=driver.send({kind:'content_loaded',key:request.key,path:request.path,bytes:encode(JSON.stringify({schema_version:'0.1',id:'favorites',session_defaults:{favorite_entries:entries},root:{id:'favorites',kind:'configurable_entry_list',bindings:{source:'session.favorite_entries'}}}))});
 expect(effects.filter(effect=>effect.kind==='diagnostic')).toEqual([]);
 expect(frame(effects).nodes.some(node=>node.kind==='list'&&node.list_items?.length===2)).toBe(true);
});
