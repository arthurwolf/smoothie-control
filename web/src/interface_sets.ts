import { file_list_source, DEFAULT_PACKAGE_LIMITS } from '@smoothie-control/browser-platform';
import {decode_interface_metadata,decode_manifest} from '@smoothie-control/core';
import {DEFAULT_LIMITS} from '@smoothie-control/contracts';
import demo_metadata_text from '../../demos/3d-printer/interface.yaml?raw';
import {resolve_interface_asset} from './interface_assets';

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
// Admission still receives the original bytes and verifies the package manifest.
// Even small files stay external; otherwise their data URLs still load eagerly.
const asset_urls=import.meta.glob<string>('../../examples/interface-sets/*/**/*.{yaml,svg,txt,png,jpg,jpeg,webp}',{eager:true,query:'?url&no-inline',import:'default'});
const shared_asset_urls=import.meta.glob<string>('../../examples/shared-screens/**/*.{yaml,svg,txt,png,jpg,jpeg,webp}',{eager:true,query:'?url&no-inline',import:'default'});

/** Resolve only a known local family; package admission still checks every manifest hash. */
export async function interface_set_source(id:InterfaceSetId):Promise<ReturnType<typeof file_list_source>>{
 if(!INTERFACE_SETS.some(family=>family.id===id))return {ok:false,error:{code:'unknown_interface',message:'Choose a listed interface family.',retryable:false}};
 const prefix=`../../examples/interface-sets/${id}/`;
 const files:File[]=[];
 try{
  const manifest_url=asset_urls[prefix+'package.yaml'];
  if(!manifest_url)return {ok:false,error:{code:'interface_missing',message:'The selected interface manifest is missing.',retryable:false}};
  const manifest_response=await fetch(manifest_url);
  if(!manifest_response.ok)throw new Error(`Interface manifest unavailable (${manifest_response.status})`);
  const manifest_bytes=new Uint8Array(await manifest_response.arrayBuffer());
  const manifest=decode_manifest(manifest_bytes,DEFAULT_LIMITS);
  if(!manifest.ok)return manifest;
  files.push(new File([manifest_bytes],'package.yaml'));
  const entries=manifest.value.files.map(member=>{
   const resolved=resolve_interface_asset({family:id,path:member.path,local:asset_urls,shared:shared_asset_urls});
   if(!resolved.ok)throw new Error(resolved.error.message);
   return [member.path,resolved.value] as const;
  });
  // Bound downloads so large packages do not monopolize the browser connection.
  for(let offset=0;offset<entries.length;offset+=8){
   const batch=await Promise.all(entries.slice(offset,offset+8).map(async([path,url])=>{
    const response=await fetch(url);
    if(!response.ok)throw new Error(`Interface asset unavailable (${response.status}): ${path}`);
    return new File([await response.blob()],path);
   }));
   files.push(...batch);
  }
 }catch(error){return {ok:false,error:{code:'interface_asset_loading',message:error instanceof Error?error.message:'The selected interface could not be downloaded. Try again.',retryable:true}};}
 if(!files.some(file=>file.name==='package.yaml'))return {ok:false,error:{code:'interface_missing',message:'The selected interface package is missing from this build.',retryable:false}};
 return file_list_source(files,DEFAULT_PACKAGE_LIMITS);
}
