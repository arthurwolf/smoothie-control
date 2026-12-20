import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY,type GestureConfiguration} from '@smoothie-control/contracts';
import {config,Driver,frame,screen} from './runtime_helpers';
const configuration:GestureConfiguration={version:1,long_ms:900,gap_ms:350,bindings:{enter:{long:{kind:'home'}},next:{double:{kind:'open_screen',path:'prepare.yaml'}}}};
it('populates authored help from active bindings and never invokes illustrative commands',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,controls:'two_button'});driver.load(screen('home'));
 const read=driver.send({kind:'gesture_action',action:{kind:'gesture_help'},configuration}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No help read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/gesture-help.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});const entries=frame(opened).nodes.find(node=>node.id==='gesture_help_entries');
 expect(entries?.list_items?.length).toBe(2);expect(entries?.list_items?.[0]?.text).toContain('Home');
 const example=frame(opened).nodes.find(node=>node.id==='gesture_help_caption');
 expect(example?.text).toBe('Example · Home · hold 900 ms');
 const effects=driver.send({kind:'input',event:{kind:'activate',timestamp:driver.now+1,source:'button',repeat:false}});
 expect(driver.runtime.get_snapshot().screen_path).toBe(read.path);expect([...opened,...effects].some(effect=>effect.kind==='read_content'||effect.kind==='machine_request')).toBe(false);
});

it('lets keyboard and encoder focus steps browse help entries and refresh the illustration',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,controls:'two_button'});driver.load(screen('home'));
 const read=driver.send({kind:'gesture_action',action:{kind:'gesture_help'},configuration}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No help read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/gesture-help.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});
 driver.send({kind:'input',event:{kind:'focus',node_id:'gesture_help_entries',timestamp:driver.now+1,source:'button',repeat:false}});
 let effects=driver.send({kind:'input',event:{kind:'focus_next',timestamp:driver.now+1,source:'encoder',repeat:false}});let stepped=frame(effects);const navigation=[...opened,...effects];
 expect(stepped.focus_id).toBe('gesture_help_entries');expect(stepped.nodes.find(node=>node.id==='gesture_help_entries')?.selected_key).toBe('enter-double');expect(stepped.nodes.find(node=>node.id==='gesture_help_caption')?.text).toContain('History Back');
 for(let index=1;index<4;index++){effects=driver.send({kind:'input',event:{kind:'focus_next',timestamp:driver.now+1,source:'encoder',repeat:false}});navigation.push(...effects);stepped=frame(effects);}
 const entries=stepped.nodes.find(node=>node.id==='gesture_help_entries');const open=entries?.list_items?.find(item=>item.key==='next-double');
 expect(stepped.focus_id).toBe('gesture_help_entries');expect(entries?.selected_key).toBe('next-double');expect(open?.text).toContain('prepare.yaml');expect(open?.value).toMatchObject({action_kind:'open_screen'});
 expect(stepped.nodes.find(node=>node.id==='gesture_help_caption')?.text).toContain('prepare.yaml');
 const arrow=driver.send({kind:'input',event:{kind:'key',key:'ArrowUp',pressed:true,modifiers:[],timestamp:driver.now+1,source:'keyboard',repeat:false}});navigation.push(...arrow);stepped=frame(arrow);
 expect(stepped.nodes.find(node=>node.id==='gesture_help_entries')?.selected_key).toBe('next-long');expect(stepped.nodes.find(node=>node.id==='gesture_help_caption')?.text).toContain('Home');
 const directional=driver.send({kind:'input',event:{kind:'focus_move',direction:'down',timestamp:driver.now+1,source:'button',repeat:false}});navigation.push(...directional);stepped=frame(directional);
 expect(stepped.nodes.find(node=>node.id==='gesture_help_entries')?.selected_key).toBe('next-double');expect(navigation.some(effect=>effect.kind==='machine_request'||effect.kind==='read_content')).toBe(false);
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

it('keeps every help section separated inside the 360-by-360 round viewport',async()=>{
 const viewport={width:360,height:360,scale:1,shape:'round' as const,density:1,orientation:'portrait' as const,safe_insets:{top:0,right:0,bottom:0,left:0}};
 const driver=new Driver({registry:COMPONENT_REGISTRY,controls:'two_button',viewport});driver.load(screen('home'));
 const read=driver.send({kind:'gesture_action',action:{kind:'gesture_help'},configuration}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No help read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/gesture-help.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});const nodes=frame(opened).nodes;
 const bounds=(id:string)=>{const node=nodes.find(candidate=>candidate.id===id);if(!node)throw Error(`Missing ${id}`);return node.bounds;};
 const entries=bounds('gesture_help_entries'),caption=bounds('gesture_help_caption'),demo=bounds('gesture_help_demo'),close=bounds('gesture_help_close');
 expect(entries.height).toBeGreaterThanOrEqual(100);
 expect(entries.y+entries.height).toBeLessThanOrEqual(caption.y);
 expect(caption.y+caption.height).toBeLessThanOrEqual(demo.y);
 expect(demo.y+demo.height).toBeLessThanOrEqual(close.y);
 expect(close.y+close.height).toBeLessThanOrEqual(viewport.height-24);
});

it('shows history Back in wheel help when no dedicated Back control is attached',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,controls:'encoder',capabilities:{input_back:false}});driver.load(screen('home'));
 const read=driver.send({kind:'gesture_action',action:{kind:'gesture_help'},configuration:{version:1,long_ms:650,gap_ms:300,bindings:{}}}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No help read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/gesture-help.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});
 expect(frame(opened).nodes.find(node=>node.id==='gesture_help_entries')?.list_items?.[1]?.text).toContain('History Back');
});

it('shows empty help without leaving space for a list or illustration', async () => {
 const driver = new Driver({ viewport: { ...config().viewport, width: 256, height: 144 } });
 try {
  driver.load(screen('caller'));
  const read = driver.send({ kind: 'navigate', target: 'shared/gestures-v1/gesture-help.yaml', mode: 'push' })
   .find(effect => effect.kind === 'read_content');
  if (!read) throw new Error('Expected the help content request');
  const bytes = await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/gesture-help.yaml', import.meta.url)).bytes();
  const rendered = frame(driver.send({ kind: 'content_loaded', key: read.key, path: read.path, bytes }));
  const caption = rendered.nodes.find(node => node.id === 'gesture_help_caption');
  expect(caption?.text).toBe('No special presses to show.');
  expect(caption?.clip.height).toBe(caption?.bounds.height);
  expect(rendered.nodes.some(node => node.id === 'gesture_help_entries' || node.id === 'gesture_help_demo')).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});
