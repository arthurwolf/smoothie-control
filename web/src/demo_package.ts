import {shared_documents,shared_licenses,shared_icons} from './shared_documents';
import {icon_bytes} from './interface_assets';
import {bundled_member, referenced_icons} from './bundled_library';
import { file_list_source, DEFAULT_PACKAGE_LIMITS, BUILTIN_INTERFACE_ID } from '@smoothie-control/browser-platform';

// Canonical authored files are bundled directly; no second generated package
// tree or cross-origin fetch is needed for the built-in demonstration.
const documents = import.meta.glob<string>('../../demos/3d-printer/*.yaml', {
 eager: true, query: '?raw', import: 'default',
});
const icons=import.meta.glob<string>('../../demos/3d-printer/icons/*.png',{eager:true,query:'?inline',import:'default'});
const licenses=import.meta.glob<string>('../../demos/3d-printer/icons/*.txt',{eager:true,query:'?raw',import:'default'});
export function printer_demo_source(): ReturnType<typeof file_list_source> {
 const files = Object.entries(documents).map(([path, document]) =>
  new File([document], path.slice(path.lastIndexOf('/') + 1), { type: 'application/yaml' }));
 const required = new Set<string>();
 const texts = [...Object.values(documents)];
 for(const [path,text] of Object.entries({...shared_documents,...shared_licenses})){
  const name='shared/'+path.split('shared-screens/')[1];
  if(!bundled_member(name,required))continue;
  texts.push(text);
  files.push(new File([text],name));
 }
 const referenced = referenced_icons(texts);
 try{
  for(const [path,data] of Object.entries(shared_icons)){
   const name='shared/'+path.split('shared-screens/')[1];
   if(!bundled_member(name,required)||(name.startsWith('shared/icons/')&&!referenced.has(name)))continue;
   const prefix='data:image/png;base64,';if(!data.startsWith(prefix))throw new Error('Shared icon encoding');files.push(new File([icon_bytes(data.slice(prefix.length))],'shared/'+path.split('shared-screens/')[1]));}
  for(const [path,data] of Object.entries(icons)){
   const prefix='data:image/png;base64,';
   if(!data.startsWith(prefix))return {ok:false,error:{code:'demo_asset_encoding',message:'The bundled demo icon is not an inline PNG.',retryable:false}};
   const bytes=icon_bytes(data.slice(prefix.length));
   files.push(new File([bytes],'icons/'+path.slice(path.lastIndexOf('/')+1),{type:'image/png'}));
  }
  for(const [path,license]of Object.entries(licenses))files.push(new File([license],'icons/'+path.slice(path.lastIndexOf('/')+1),{type:'text/plain'}));
 }catch{return {ok:false,error:{code:'demo_asset_encoding',message:'A bundled demo icon could not be decoded.',retryable:false}};}
 const source = file_list_source(files, DEFAULT_PACKAGE_LIMITS);
 // Stored under one stable id so reselecting the demo replaces its files instead of adding a copy.
 return source.ok ? { ok: true, value: { ...source.value, label: 'Built-in demo', interface_id: BUILTIN_INTERFACE_ID } } : source;
}
