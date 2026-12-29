import { type DownloadedFile, file_list_source, DEFAULT_PACKAGE_LIMITS } from '@smoothie-control/browser-platform';
import {decode_interface_metadata, decode_package_metadata} from '@smoothie-control/core';
import {DEFAULT_LIMITS} from '@smoothie-control/contracts';
import demo_metadata_text from '../../demos/3d-printer/interface.yaml?raw';
import {bundled_member, referenced_icons} from './bundled_library';
import {shared_documents,shared_licenses,shared_icons} from './shared_documents';
import {selected_files,resolve_interface_asset} from './interface_assets';

/** Built-in packages remain the same authored files used on SD cards. */
const installation_metadata=import.meta.glob<string>('../../examples/interface-sets/*/interface.yaml',{eager:true,query:'?raw',import:'default'});
/** Built-in catalogue is derived from the same descriptors installed on SD. */
export const INTERFACE_SETS=Object.entries(installation_metadata).map(([path,text])=>{
 const id=path.split('/').at(-2)!;
 const decoded=decode_interface_metadata(new TextEncoder().encode(text),id,DEFAULT_LIMITS);
 if(!decoded.ok)throw new Error(`Invalid built-in interface ${id}: ${decoded.error.message}`);
 return {...decoded.value,label:decoded.value.title,detail:decoded.value.description};
}).sort((a,b)=>a.id<b.id?-1:a.id>b.id?1:0);
const demo_metadata=decode_interface_metadata(new TextEncoder().encode(demo_metadata_text),'demo',DEFAULT_LIMITS);
if(!demo_metadata.ok)throw new Error(`Invalid demo interface metadata: ${demo_metadata.error.message}`);
export const BUILTIN_INTERFACE_CATALOGUE=[demo_metadata.value,...INTERFACE_SETS.map(({schema_version,id,title,description})=>({schema_version,id,title,description}))];
export type InterfaceSetId = string;

// Import URLs only: embedding the full catalogue made the entry bundle 60 MB.
// The family folder is listed as plain files (plan A9: package.yaml has no `files:` list), plus the shared library.
// Even small files stay external; otherwise their data URLs still load eagerly.
const asset_urls=import.meta.glob<string>('../../examples/interface-sets/*/**/*.{yaml,svg,txt,png,jpg,jpeg,gif}',{eager:true,query:'?url&no-inline',import:'default'});
const shared_asset_urls=import.meta.glob<string>('../../examples/shared-screens/**/*.{yaml,svg,txt,png,jpg,jpeg,gif}',{eager:true,query:'?url&no-inline',import:'default'});

/** Content storage id of a built-in family; the authored demo uses `BUILTIN_INTERFACE_ID` (`builtin:demo`). */
export function builtin_interface_id(family:string):string{return `builtin:${family}`;}
/** Materialize the family folder, common library and the machine task dependencies declared for this family. */
export async function interface_set_source(id:InterfaceSetId):Promise<ReturnType<typeof file_list_source>>{
 if(!INTERFACE_SETS.some(family=>family.id===id))return {ok:false,error:{code:'unknown_interface',message:'Choose a listed interface family.',retryable:false}};
 const prefix=`../../examples/interface-sets/${id}/`;
 const files:DownloadedFile[]=[];
 try{
  const package_url=asset_urls[prefix+'package.yaml'];
  if(!package_url)return {ok:false,error:{code:'interface_missing',message:'The selected interface package.yaml is missing.',retryable:false}};
  const package_response=await fetch(package_url);
  if(!package_response.ok)throw new Error(`Interface asset unavailable (${package_response.status}): package.yaml`);
  const package_bytes=await package_response.arrayBuffer();
  const metadata=decode_package_metadata(new Uint8Array(package_bytes),DEFAULT_LIMITS);
  if(!metadata.ok)return metadata;
  files.push({name:'package.yaml',content:package_bytes});
  const required=new Set(metadata.value.required_content);
  const shared_prefix='../../examples/shared-screens/';
  const local_paths=Object.keys(asset_urls).filter(key=>key.startsWith(prefix)).map(key=>key.slice(prefix.length));
  const shared_paths=Object.keys(shared_asset_urls).map(key=>'shared/'+key.slice(shared_prefix.length))
   .filter(path=>bundled_member(path,required));
  const paths=new Set([...local_paths,...shared_paths]);
  for(const path of required)if(!paths.has(path))return {ok:false,error:{code:'interface_missing',message:`Required content ${path} is missing from this build.`,retryable:false}};
  paths.delete('package.yaml');
  const entries=[...paths].map(path=>{
   const resolved=resolve_interface_asset({family:id,path,local:asset_urls,shared:shared_asset_urls});
   if(!resolved.ok)throw new Error(resolved.error.message);
   return [path,resolved.value] as const;
  });
  const is_icon = ([path]: readonly [string, string]): boolean => path.startsWith('shared/icons/') && path.endsWith('.png');
  const probes=entries.some(([name])=>name.startsWith('shared/machine-v1/probing/'))
   ?(await import('./probe_documents')).probe_documents:{};
  files.push(...await selected_files(entries.filter(entry => !is_icon(entry)),{...shared_documents,...shared_licenses,...probes}));
  const decoder = new TextDecoder();
  const icons = referenced_icons(files.filter(file => file.name.endsWith('.yaml')).map(file => decoder.decode(file.content)));
  for(const path of icons)if(!paths.has(path))throw new Error(`Missing interface icon: ${path}`);
  files.push(...await selected_files(entries.filter(entry => is_icon(entry) && (icons.has(entry[0]) || required.has(entry[0]))),shared_icons));
 }catch(error){return {ok:false,error:{code:'interface_asset_loading',message:error instanceof Error?error.message:'The selected interface could not be downloaded. Try again.',retryable:true}};}
 const source=file_list_source(files,DEFAULT_PACKAGE_LIMITS);
 return source.ok?{ok:true,value:{...source.value,label:`Built-in ${id}`,interface_id:builtin_interface_id(id)}}:source;
}
