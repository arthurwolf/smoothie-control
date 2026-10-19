import {expect,it} from 'bun:test';
import {decode_manifest,decode_screen,decode_theme} from '@smoothie-control/core';
import {DEFAULT_LIMITS,type ScreenDefinition,type ThemeTokens} from '@smoothie-control/contracts';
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
  else if(member.path.endsWith('.yaml'))screens.set(member.path,required(decode_screen(bytes,DEFAULT_LIMITS,member.path)));
 }
 expect(validate_package_references({manifest,screens,themes,limits:DEFAULT_LIMITS}).ok).toBe(true);
 expect(screens.has('shared/device-v1/responsive/wifi.yaml')).toBe(true);
 expect(screens.has('shared/device-v1/responsive/interfaces.yaml')).toBe(true);
},120_000);
