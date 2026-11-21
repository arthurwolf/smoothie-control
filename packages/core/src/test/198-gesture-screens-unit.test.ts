import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from '@smoothie-control/contracts';
import {decode_package_metadata,decode_screen} from '../index';
import {Driver,frame} from './runtime_helpers';
for(const name of ['context','favorites','gesture-help','item-help','brightness','machine-controls']){
 it(`decodes and renders the authored ${name} YAML through the ordinary engine`,async()=>{
  const bytes=new Uint8Array(await Bun.file(new URL(`../../../../examples/shared-screens/gestures-v1/${name}.yaml`,import.meta.url)).arrayBuffer());
  const decoded=decode_screen(bytes,DEFAULT_LIMITS,name+'.yaml',{registry:COMPONENT_REGISTRY});if(!decoded.ok)throw Error(decoded.error.message);expect(decoded.ok).toBe(true);
  const driver=new Driver({registry:COMPONENT_REGISTRY});const read=driver.send({kind:'start',interface_id:'fixture',entry_screen:name+'.yaml'}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No read');
  const effects=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});expect(effects.filter(effect=>effect.kind==='diagnostic')).toEqual([]);expect(frame(effects).nodes.some(node=>node.kind==='button'&&node.text==='Back')).toBe(true);
  expect(effects.some(effect=>effect.kind==='machine_request')).toBe(false);
 },30000);
}

it('resolves every first-party shared utility reference in the one SD shared library',async()=>{
 // Plan A9: package.yaml is metadata only; shared screens are not pinned per package but live once under shared/.
 const project=new URL('../../../../',import.meta.url);
 const library=[...new Bun.Glob('*.yaml').scanSync(new URL('examples/shared-screens/gestures-v1/',project).pathname)].map(name=>`shared/gestures-v1/${name}`).sort();
 expect(library).toEqual(['brightness','context','favorite-settings','favorites','gesture-help','item-help','machine-controls','machine-status','reorder','screen-context','settings'].map(name=>`shared/gestures-v1/${name}.yaml`).sort());
 const folders=['demos/3d-printer/'];
 for await(const path of new Bun.Glob('*/package.yaml').scan(new URL('examples/interface-sets/',project).pathname))folders.push('examples/interface-sets/'+path.slice(0,-'package.yaml'.length));
 expect(folders.length).toBe(12);
 for(const folder of folders){
  const decoded=decode_package_metadata(new Uint8Array(await Bun.file(new URL(folder+'package.yaml',project)).arrayBuffer()),DEFAULT_LIMITS);if(!decoded.ok)throw Error(folder+': '+decoded.error.message);
  for(const name of new Bun.Glob('**/*.yaml').scanSync(new URL(folder,project).pathname)){
   const text=await Bun.file(new URL(folder+name,project)).text();
   for(const match of text.matchAll(/shared\/gestures-v1\/[a-z0-9-]+\.yaml/g))expect(library).toContain(match[0]);
  }
 }
},120000);
