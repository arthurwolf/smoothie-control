import {expect,it} from 'bun:test';
import {COMPONENT_REGISTRY,DEFAULT_LIMITS} from '@smoothie-control/contracts';
import {decode_manifest,decode_screen} from '../index';
import {Driver,frame} from './runtime_helpers';
for(const name of ['context','favorites','gesture-help','item-help','brightness','machine-controls']){
 it(`decodes and renders the authored ${name} YAML through the ordinary engine`,async()=>{
  const bytes=new Uint8Array(await Bun.file(new URL(`../../../../examples/shared-screens/gestures-v1/${name}.yaml`,import.meta.url)).arrayBuffer());
  const decoded=decode_screen(bytes,DEFAULT_LIMITS,name+'.yaml',{registry:COMPONENT_REGISTRY});if(!decoded.ok)throw Error(decoded.error.message);expect(decoded.ok).toBe(true);
  const driver=new Driver({registry:COMPONENT_REGISTRY});const read=driver.send({kind:'start',package_revision:'fixture',entry_screen:name+'.yaml'}).find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No read');
  const effects=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});expect(effects.filter(effect=>effect.kind==='diagnostic')).toEqual([]);expect(frame(effects).nodes.some(node=>node.kind==='button'&&node.text==='Back')).toBe(true);
  expect(effects.some(effect=>effect.kind==='machine_request')).toBe(false);
 });
}

it('pins the actual utility YAML bytes in every first-party package inventory',async()=>{
 const project=new URL('../../../../',import.meta.url);
 const manifests=['demos/3d-printer/package.yaml'];
 for await(const path of new Bun.Glob('*/package.yaml').scan(new URL('examples/interface-sets/',project).pathname))manifests.push('examples/interface-sets/'+path);
 expect(manifests.length).toBe(12);
 for(const path of manifests){
  const decoded=decode_manifest(new Uint8Array(await Bun.file(new URL(path,project)).arrayBuffer()),DEFAULT_LIMITS);if(!decoded.ok)throw Error(path+': '+decoded.error.message);
  const utilities=decoded.value.files.filter(file=>file.path.startsWith('shared/gestures-v1/'));expect(utilities.length).toBe(6);
  for(const file of utilities){const bytes=new Uint8Array(await Bun.file(new URL('examples/shared-screens/'+file.path.slice('shared/'.length),project)).arrayBuffer());expect(bytes.length).toBe(file.byte_length);expect(new Bun.CryptoHasher('sha256').update(bytes).digest('hex')).toBe(file.sha256);}
 }
});
