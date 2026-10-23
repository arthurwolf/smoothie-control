import {decode_interface_metadata,decode_manifest,decode_screen,valid_interface_settings,INTERFACE_SELECTOR_PATH,normalize_content_path} from '@smoothie-control/core';
import {DEFAULT_LIMITS,type InterfaceMetadata,type Result} from '@smoothie-control/contracts';
import {success,failure,boundary_error} from '../result';
import {directory_source,type DirectoryHandle} from './directory_source';
import {bounded_stream,DEFAULT_PACKAGE_LIMITS,type PackageSource} from './source';
export interface InstalledInterface {readonly metadata:InterfaceMetadata;readonly source:()=>PackageSource}
export interface InterfaceCatalogue {readonly interfaces:readonly InstalledInterface[];readonly rejected:readonly {id:string;message:string}[]}
/** Read one bounded file from an explicitly granted SD root; the browser cannot follow filesystem symlinks. */
async function read_file(root:DirectoryHandle,path:string,max:number,signal:AbortSignal):Promise<Result<Uint8Array>>{
 const checked=normalize_content_path(path);if(!checked.ok)return checked;
 try{const parts=checked.value.split('/');let directory=root;for(const part of parts.slice(0,-1))directory=await directory.getDirectoryHandle(part);const file=await(await directory.getFileHandle(parts.at(-1)!)).getFile();return bounded_stream(file.stream(),max,signal);}catch(error){return {ok:false,error:boundary_error(error,'Read SD interface file')};}
}
/** Discover installation folders once per explicit grant/refresh; malformed entries remain visible as diagnostics. */
export async function discover_sd_interfaces(root:DirectoryHandle,crypto:Crypto):Promise<Result<InterfaceCatalogue>>{
 const interfaces:InstalledInterface[]=[];const rejected:{id:string;message:string}[]=[];const signal=new AbortController().signal;
 try{
  const directory=await root.getDirectoryHandle('interfaces');const folders:[string,DirectoryHandle][]=[];
  let count=0;const folded_counts=new Map<string,number>();
  for await(const [id,handle] of directory.entries()){
   folded_counts.set(id.toLowerCase(),(folded_counts.get(id.toLowerCase())??0)+1);
   if(++count>256)return failure('interface_catalogue_limit','SD interfaces directory has more than 256 entries.',false);
   if(handle.kind!=='directory')continue;
   if(!/^[a-z][a-z0-9_-]{0,47}$/u.test(id)){rejected.push({id,message:'Invalid interface folder name'});continue;}
   folders.push([id,handle]);
  }
  if(folders.length>64)return failure('interface_catalogue_limit','Install at most 64 interface folders.',false);
  for(const [id,folder] of folders.sort(([a],[b])=>a<b?-1:a>b?1:0)){
   if(folded_counts.get(id)!==1){rejected.push({id,message:'Case-colliding installation folder'});continue;}
   const manifest_bytes=await read_file(root,`interfaces/${id}/package.yaml`,DEFAULT_LIMITS.max_package_bytes,signal);
   const metadata_bytes=await read_file(root,`interfaces/${id}/interface.yaml`,4096,signal);
   const manifest=manifest_bytes.ok?decode_manifest(manifest_bytes.value,DEFAULT_LIMITS):manifest_bytes;
   const metadata=metadata_bytes.ok?decode_interface_metadata(metadata_bytes.value,id,DEFAULT_LIMITS):metadata_bytes;
   if(!manifest.ok||!metadata.ok){rejected.push({id,message:!manifest.ok?manifest.error.message:!metadata.ok?metadata.error.message:'Invalid metadata'});continue;}
   const pinned=manifest.value.files.find(file=>file.path==='interface.yaml');
   const digest=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',Uint8Array.from(metadata_bytes.ok?metadata_bytes.value:new Uint8Array())))).map(byte=>byte.toString(16).padStart(2,'0')).join('');
   if(!pinned||!metadata_bytes.ok||pinned.byte_length!==metadata_bytes.value.length||pinned.sha256!==digest){rejected.push({id,message:'interface.yaml is not hash-pinned by package.yaml'});continue;}
   let settings_ok=true;
   // Every per-size candidate of the three contract screens must be inventoried, intact and decoded (per-size-screens-v0.1 section 2).
   contract_screens: for(const logical of ['settings.yaml',INTERFACE_SELECTOR_PATH,manifest.value.entry_screen]){
    const set=manifest.value.screens?.find(entry=>entry.logical===logical);
    for(const path of set?set.files.map(file=>file.path):[logical]){
     const record=manifest.value.files.find(file=>file.path===path);
     const bytes=record?await read_file(root,path.startsWith('shared/')?path:`interfaces/${id}/${path}`,record.byte_length,signal):undefined;
     if(!record||!bytes?.ok||bytes.value.length!==record.byte_length){settings_ok=false;break contract_screens;}
     const hash=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',Uint8Array.from(bytes.value)))).map(byte=>byte.toString(16).padStart(2,'0')).join('');
     const screen=decode_screen(bytes.value,DEFAULT_LIMITS,path);
     if(hash!==record.sha256||!screen.ok||(logical==='settings.yaml'&&!valid_interface_settings(screen.value))||(logical===manifest.value.entry_screen&&!valid_interface_settings(screen.value,'settings.yaml'))){settings_ok=false;break contract_screens;}
    }
   }
   if(!settings_ok){rejected.push({id,message:'Missing, invalid or unreachable Settings selector contract'});continue;}
   const paths=['package.yaml',...manifest.value.files.map(file=>file.path)];
   const manifest_snapshot=manifest_bytes.ok?manifest_bytes.value.slice():new Uint8Array();
   interfaces.push({metadata:metadata.value,source:()=>{
    let disposed=false;const local=directory_source(folder,DEFAULT_PACKAGE_LIMITS);
    return {label:metadata.value.title,inventory:'complete',paths:async signal=>{if(disposed)return failure('disposed','SD source closed',false);const found=await local.paths(signal);return found.ok?success([...found.value,...paths.filter(path=>path.startsWith('shared/'))]):found;},read:async(path,max,read_signal)=>{
     if(disposed||read_signal.aborted)return failure('cancelled','SD source closed or cancelled');
     if(!paths.includes(path))return failure('content_path_missing','File is not declared by this interface',false);
     if(path==='package.yaml')return manifest_snapshot.byteLength<=max?success(manifest_snapshot.slice()):failure('byte_limit','Manifest exceeds read limit',false);
     return read_file(root,path.startsWith('shared/')?path:`interfaces/${id}/${path}`,Math.min(max,DEFAULT_PACKAGE_LIMITS.max_file_bytes),read_signal);
    },dispose(){disposed=true;local.dispose();}};
   }});
  }
  return success({interfaces,rejected});
 }catch(error){return {ok:false,error:boundary_error(error,'Discover SD interfaces')};}
}
