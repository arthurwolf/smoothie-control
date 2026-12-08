import { file_list_source, DEFAULT_PACKAGE_LIMITS, BUILTIN_INTERFACE_ID } from '@smoothie-control/browser-platform';

// Canonical authored files are bundled directly; no second generated package
// tree or cross-origin fetch is needed for the built-in demonstration.
const documents = import.meta.glob<string>('../../demos/3d-printer/*.yaml', {
 eager: true, query: '?raw', import: 'default',
});
const icons=import.meta.glob<string>('../../demos/3d-printer/icons/*.png',{eager:true,query:'?inline',import:'default'});
const shared_documents=import.meta.glob<string>(['../../examples/shared-screens/**/*.yaml','!../../examples/shared-screens/machine-v1/**'],{eager:true,query:'?raw',import:'default'});
const shared_icons=import.meta.glob<string>(['../../examples/shared-screens/**/*.png','!../../examples/shared-screens/machine-v1/**'],{eager:true,query:'?inline',import:'default'});
const shared_licenses=import.meta.glob<string>(['../../examples/shared-screens/**/*.txt','!../../examples/shared-screens/machine-v1/**'],{eager:true,query:'?raw',import:'default'});
const licenses=import.meta.glob<string>('../../demos/3d-printer/icons/*.txt',{eager:true,query:'?raw',import:'default'});
export function printer_demo_source(): ReturnType<typeof file_list_source> {
 const files = Object.entries(documents).map(([path, document]) =>
  new File([document], path.slice(path.lastIndexOf('/') + 1), { type: 'application/yaml' }));
 for(const [path,text] of Object.entries({...shared_documents,...shared_licenses}))files.push(new File([text],'shared/'+path.split('shared-screens/')[1]));
 try{
  for(const [path,data] of Object.entries(shared_icons)){const prefix='data:image/png;base64,';if(!data.startsWith(prefix))throw new Error('Shared icon encoding');files.push(new File([Uint8Array.from(atob(data.slice(prefix.length)),character=>character.charCodeAt(0))],'shared/'+path.split('shared-screens/')[1]));}
  for(const [path,data] of Object.entries(icons)){
   const prefix='data:image/png;base64,';
   if(!data.startsWith(prefix))return {ok:false,error:{code:'demo_asset_encoding',message:'The bundled demo icon is not an inline PNG.',retryable:false}};
   const bytes=Uint8Array.from(atob(data.slice(prefix.length)),character=>character.charCodeAt(0));
   files.push(new File([bytes],'icons/'+path.slice(path.lastIndexOf('/')+1),{type:'image/png'}));
  }
  for(const [path,license]of Object.entries(licenses))files.push(new File([license],'icons/'+path.slice(path.lastIndexOf('/')+1),{type:'text/plain'}));
 }catch{return {ok:false,error:{code:'demo_asset_encoding',message:'A bundled demo icon could not be decoded.',retryable:false}};}
 const source = file_list_source(files, DEFAULT_PACKAGE_LIMITS);
 // Stored under one stable id so reselecting the demo replaces its files instead of adding a copy.
 return source.ok ? { ok: true, value: { ...source.value, label: 'Built-in demo', interface_id: BUILTIN_INTERFACE_ID } } : source;
}
