import {expect,it} from 'bun:test';
import {decode_manifest,decode_screen,decode_theme,valid_interface_settings} from '@smoothie-control/core';
import {COMPONENT_REGISTRY,DEFAULT_LIMITS,type ScreenDefinition,type ThemeTokens} from '@smoothie-control/contracts';
import {validate_package_references} from '../../../core/src/packages/package_validator';
import {required} from '../../../core/src/test/runtime_helpers';

const examples=new URL('../../../../examples/',import.meta.url);
const catalogue=await Bun.file(new URL('interface-sets/catalogue.json',examples)).json() as {interfaces:{id:string}[]};

for(const {id} of catalogue.interfaces)it(`should admit all declared screen references for ${id} with its shared device library`,async()=>{
 const prefix=`interface-sets/${id}/`;
 const manifest=required(decode_manifest(new Uint8Array(await Bun.file(new URL(prefix+'package.yaml',examples)).arrayBuffer()),DEFAULT_LIMITS));
 const screens=new Map<string,ScreenDefinition>();
 const themes=new Map<string,ThemeTokens>();
 for(const member of manifest.files){
  const location=member.path.startsWith('shared/')?'shared-screens/'+member.path.slice(7):prefix+member.path;
  const bytes=new Uint8Array(await Bun.file(new URL(location,examples)).arrayBuffer());
  expect(bytes.length).toBe(member.byte_length);
  expect(new Bun.CryptoHasher('sha256').update(bytes).digest('hex')).toBe(member.sha256);
  if(member.path===manifest.theme)themes.set(member.path,required(decode_theme(bytes,DEFAULT_LIMITS)));
  else if(member.path!=='interface.yaml'&&member.path.endsWith('.yaml'))screens.set(member.path,required(decode_screen(bytes,DEFAULT_LIMITS,member.path,{registry:COMPONENT_REGISTRY})));
 }
 expect(valid_interface_settings(screens.get('settings.yaml')!)).toBe(true);
 expect(valid_interface_settings(screens.get(manifest.entry_screen)!,'settings.yaml')).toBe(true);
 expect(validate_package_references({manifest,screens,themes,limits:DEFAULT_LIMITS}).ok).toBe(true);
 expect(screens.has('shared/device-v1/responsive/wifi.yaml')).toBe(true);
 expect(screens.has('shared/device-v1/responsive/interfaces.yaml')).toBe(true);
},120_000);

it('should enforce the same Settings and entry contract for the authored demo',async()=>{
 const root=new URL('../../../../demos/3d-printer/',import.meta.url);
 const manifest=required(decode_manifest(new Uint8Array(await Bun.file(new URL('package.yaml',root)).arrayBuffer()),DEFAULT_LIMITS));
 const read=async(path:string)=>required(decode_screen(new Uint8Array(await Bun.file(new URL(path,root)).arrayBuffer()),DEFAULT_LIMITS,path,{registry:COMPONENT_REGISTRY}));
 expect(valid_interface_settings(await read('settings.yaml'))).toBe(true);
 expect(valid_interface_settings(await read(manifest.entry_screen),'settings.yaml')).toBe(true);
});
