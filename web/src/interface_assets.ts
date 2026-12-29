import type {DownloadedFile} from '@smoothie-control/browser-platform';
import {normalize_content_path} from '@smoothie-control/core';
import type {Result} from '@smoothie-control/contracts';

/** Inline PNG bytes for File. Retain atob validation in older embedded browsers. */
export function icon_bytes(encoded: string): Uint8Array<ArrayBuffer> {
 const arrays = Uint8Array as typeof Uint8Array & { fromBase64?: (value: string) => Uint8Array<ArrayBuffer> };
 if (typeof arrays.fromBase64 === 'function') return arrays.fromBase64(encoded);
 return Uint8Array.from(atob(encoded), character => character.charCodeAt(0));
}

interface InterfaceAssetRequest {
 readonly family:string;
 readonly path:string;
 readonly local:Readonly<Record<string,string>>;
 readonly shared:Readonly<Record<string,string>>;
}

/** Resolve a declared content member to a bundled URL without broadening its path namespace. */
export function resolve_interface_asset(request:InterfaceAssetRequest):Result<string>{
 const path=normalize_content_path(request.path);
 if(!path.ok)return path;
 const prefix='shared/';
 const url=path.value.startsWith(prefix)
  ?request.shared['../../examples/shared-screens/'+path.value.slice(prefix.length)]
  :request.local[`../../examples/interface-sets/${request.family}/${path.value}`];
 return url?{ok:true,value:url}:{ok:false,error:{code:'interface_asset_missing',message:`Missing declared interface asset: ${path.value}`,retryable:false}};
}

/** Fetch up to eight members at a time and keep each response in its original buffer. */
export async function download_interface_files(
 entries:readonly (readonly [string,string])[],
 request:(url:string)=>Promise<Response>=url=>fetch(url),
):Promise<DownloadedFile[]>{
 const urls = [...new Set(entries.map(([, url]) => url))];
 const buffers = new Map<string, ArrayBuffer>();
 for(let offset=0;offset<urls.length;offset+=8){
  await Promise.all(urls.slice(offset,offset+8).map(async url=>{
   const response=await request(url);
   if(!response.ok)throw new Error(`Interface asset unavailable (${response.status}): ${entries.find(entry=>entry[1]===url)?.[0]}`);
   buffers.set(url, await response.arrayBuffer());
  }));
 }
 return entries.map(([name,url])=>({name,content:buffers.get(url)!}));
}

/** Materialize only selected members, retaining their declared names and order.
 * A local screen with a similar name must never shadow a shared document.
 */
export async function selected_files(
 entries:readonly (readonly [string,string])[],
 bundled:Readonly<Record<string,string>>,
):Promise<DownloadedFile[]>{
 const prefix='../../examples/shared-screens/';
 const inline=new Map<string,ArrayBuffer>();
 const external=entries.filter(([name])=>{
  if(!name.startsWith('shared/'))return true;
  const data=bundled[prefix+name.slice('shared/'.length)];
  if(data===undefined)return true;
  const png='data:image/png;base64,';
  if(name.endsWith('.png')&&!data.startsWith(png))throw new Error('Invalid shared icon: '+name);
  inline.set(name,name.endsWith('.png')?icon_bytes(data.slice(png.length)).buffer:new TextEncoder().encode(data).buffer);
  return false;
 });
 const downloaded=await download_interface_files(external);
 let index=0;
 return entries.map(([name])=>{
  const content=inline.get(name);
  return content===undefined?downloaded[index++]!:{name,content};
 });
}
