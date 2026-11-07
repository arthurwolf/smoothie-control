// Ours
import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY,type CoreEffect} from '@smoothie-control/contracts';
import {Driver,frame,screen} from './runtime_helpers';

/** Drive the actual YAML editor with explicit, isolated host preference fixtures. */
async function open_favorites(kind='open_screen'):Promise<{driver:Driver;effects:readonly CoreEffect[]}>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,controls:'two_button'});driver.load(screen('home'));
 driver.send({kind:'host_root_changed',root:'settings',value:{favorites:{destinations:[{key:'prepare.yaml',text:'Preparation'}],macros:[{key:'park',text:'Park'}],available:true,busy:false,status:'Saved',selected_id:'prepare',label:'Preparation',kind,path:'prepare.yaml',entries:[{key:'prepare',text:'Preparation'},{key:'park',text:'Park'}]}},rejected:[]});
 const read=driver.send({kind:'navigate',target:'shared/gestures-v1/favorite-settings.yaml',mode:'push'}).find(effect=>effect.kind==='read_content');
 if(!read||read.kind!=='read_content')throw Error('Expected favorite settings content read');
 const file=Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/favorite-settings.yaml',import.meta.url));
 expect(await file.exists()).toBe(true);
 const effects=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes:new Uint8Array(await file.arrayBuffer())});
 if(!effects.some(effect=>effect.kind==='render'))throw Error(JSON.stringify(driver.runtime.get_snapshot().last_error));
 return {driver,effects};
}
it('shows configured favorite labels and the current target in the YAML editor',async()=>{
 const {effects}=await open_favorites();const nodes=frame(effects).nodes;
 expect(nodes.find(node=>node.id==='favorite_settings_entries')?.list_items?.[1]?.key).toBe('park');
 expect(nodes.find(node=>node.id==='favorite_settings_label')?.value).toBe('Preparation');
 expect(nodes.find(node=>node.id==='favorite_settings_path')?.value).toBe('prepare.yaml');
});
it('requests add, remove and reordering without executing a favorite',async()=>{
 const {driver}=await open_favorites();
 for(const [id,key] of [['add','add'],['up','up'],['down','down'],['remove','remove']] as const){
  driver.send({kind:'input',event:{kind:'focus',node_id:`favorite_settings_${id}`,timestamp:driver.now+1,source:'button',repeat:false}});
  const effects=driver.send({kind:'input',event:{kind:'activate',timestamp:driver.now+1,source:'button',repeat:false}});
  expect(effects.find(effect=>effect.kind==='setting_write')).toMatchObject({kind:'setting_write',key:`favorites.${key}`,value:true});
  expect(effects.some(effect=>effect.kind==='machine_request'||effect.kind==='read_content')).toBe(false);
 }
});

it('offers inert destination and macro choices for favorites',async()=>{
 for(const [kind,node,key,value] of [['open_screen','destinations','path','prepare.yaml'],['run_macro','macros','macro_id','park']] as const){
  const {driver,effects}=await open_favorites(kind);
  expect(frame(effects).nodes.find(candidate=>candidate.id===`favorite_settings_${node}`)?.list_items?.[0]?.key).toBe(value);
  const selected=driver.send({kind:'input',event:{kind:'select_item',node_id:`favorite_settings_${node}`,item_key:value,timestamp:driver.now+1,source:'touch',repeat:false}});
  expect(selected.find(effect=>effect.kind==='setting_write')).toMatchObject({kind:'setting_write',key:`favorites.${key}`,value});
  expect(selected.some(effect=>effect.kind==='machine_request'||effect.kind==='read_content')).toBe(false);
 }
});
