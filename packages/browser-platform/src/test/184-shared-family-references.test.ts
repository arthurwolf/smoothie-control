import {expect,it} from 'bun:test';
import {decode_package_metadata,decode_screen,decode_theme,valid_interface_settings} from '@smoothie-control/core';
import {folder_inventory} from './support/folder_inventory';
import {shared_package_path} from '../content/interface_ids';
import {COMPONENT_REGISTRY,DEFAULT_LIMITS,type ScreenDefinition,type ThemeTokens} from '@smoothie-control/contracts';
import {required} from '../../../core/src/test/runtime_helpers';

const examples=new URL('../../../../examples/',import.meta.url);
const catalogue=await Bun.file(new URL('interface-sets/catalogue.json',examples)).json() as {interfaces:{id:string}[]};

for(const {id} of catalogue.interfaces)it(`should admit all declared screen references for ${id} with its shared device library`,async()=>{
 const prefix=`interface-sets/${id}/`;
 const files=await folder_inventory(new URL(prefix,examples),new URL('shared-screens/',examples));
 const manifest=required(decode_package_metadata(files.get('package.yaml')!,DEFAULT_LIMITS));
 const screens=new Map<string,ScreenDefinition>();
 const themes=new Map<string,ThemeTokens>();
 const required_content=new Set(manifest.required_content);
 for(const [path,bytes] of files){
  if(!shared_package_path(path,required_content))continue;
  if(path===manifest.theme)themes.set(path,required(decode_theme(bytes,DEFAULT_LIMITS)));
  else if(path!=='interface.yaml'&&path!=='package.yaml'&&path.endsWith('.yaml')){
   const decoded=decode_screen(bytes,DEFAULT_LIMITS,path,{registry:COMPONENT_REGISTRY});
   if(!decoded.ok)throw Error(`${id}/${path}: ${decoded.error.code}: ${decoded.error.message}`);
   screens.set(path,decoded.value);
  }
 }
 expect(valid_interface_settings(screens.get('settings.yaml')!)).toBe(true);
 expect(valid_interface_settings(screens.get(manifest.entry_screen)!,'settings.yaml')).toBe(true);
 // Every shared reference resolves inside the one SD shared library listed with the folder.
 expect(screens.has('shared/device-v1/responsive/wifi.yaml')).toBe(true);
 expect(screens.has('shared/device-v1/responsive/interfaces.yaml')).toBe(true);
},120_000);

it('should enforce the same Settings and entry contract for the authored demo',async()=>{
 const root=new URL('../../../../demos/3d-printer/',import.meta.url);
 const manifest=required(decode_package_metadata(new Uint8Array(await Bun.file(new URL('package.yaml',root)).arrayBuffer()),DEFAULT_LIMITS));
 const read=async(path:string)=>required(decode_screen(new Uint8Array(await Bun.file(new URL(path,root)).arrayBuffer()),DEFAULT_LIMITS,path,{registry:COMPONENT_REGISTRY}));
 expect(valid_interface_settings(await read('settings.yaml'))).toBe(true);
 expect(valid_interface_settings(await read(manifest.entry_screen),'settings.yaml')).toBe(true);
});
