import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY,type GestureConfiguration} from '@smoothie-control/contracts';
import {Driver,frame,screen} from './runtime_helpers';
const configuration:GestureConfiguration={version:1,long_ms:900,gap_ms:350,bindings:{enter:{long:{kind:'home'}},next:{double:{kind:'open_screen',path:'prepare.yaml'}}}};
it('populates authored help from active bindings and never invokes illustrative commands',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,controls:'two_button'});driver.load(screen('home'));
 const read=driver.send({kind:'gesture_action',action:{kind:'gesture_help'},configuration}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No help read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/gesture-help.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});const entries=frame(opened).nodes.find(node=>node.id==='gesture_help_entries');
 expect(entries?.list_items?.length).toBe(6);expect(entries?.list_items?.[0]?.text).toContain('Home');expect(entries?.list_items?.find(item=>item.key==='next-double')?.text).toContain('prepare.yaml');
 driver.send({kind:'input',event:{kind:'focus',node_id:'gesture_help_entries',timestamp:driver.now+1,source:'button',repeat:false}});
 const selected=driver.send({kind:'input',event:{kind:'select_item',node_id:'gesture_help_entries',item_key:'next-double',timestamp:driver.now+1,source:'button',repeat:false}});
 expect(frame(selected).nodes.find(node=>node.id==='gesture_help_caption')?.text).toContain('prepare.yaml');
 const effects=driver.send({kind:'input',event:{kind:'activate',timestamp:driver.now+1,source:'button',repeat:false}});
 expect(driver.runtime.get_snapshot().screen_path).toBe(read.path);expect([...opened,...selected,...effects].some(effect=>effect.kind==='read_content'||effect.kind==='machine_request')).toBe(false);
});

it('animates the illustrated press while reduced-motion capability keeps the diagram still',async()=>{
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/gesture-help.yaml',import.meta.url)).arrayBuffer());
 for(const motion of [true,false]){
  const driver=new Driver({registry:COMPONENT_REGISTRY,controls:'two_button',capabilities:{motion}});driver.load(screen('home'));
  const read=driver.send({kind:'gesture_action',action:{kind:'gesture_help'},configuration}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No help read');
  const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});
  const first=frame(opened).nodes.find(node=>node.id==='gesture_help_demo')?.draw;
  const later=frame(driver.send({kind:'tick'},450)).nodes.find(node=>node.id==='gesture_help_demo')?.draw;
  if(motion)expect(later).not.toEqual(first);else expect(later).toEqual(first);
 }
});
