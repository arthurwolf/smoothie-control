import type { Limits, PackageMetadata, ScError, ThemeTokens } from '@smoothie-control/contracts';
import { decode_theme, resolve_theme } from '@smoothie-control/core';
import type { ContentFiles } from './content_files';
/** Package defaults remain available; an explicit host preference is the final token layer. */
export async function load_package_theme(input:{content_files:Pick<ContentFiles,'read'>;interface_id:string;metadata:Pick<PackageMetadata,'theme'>;base:ThemeTokens;user_override?:ThemeTokens;limits:Limits;signal:AbortSignal;report:(error:ScError)=>void}):Promise<ThemeTokens>{
 const resolve=(package_theme?:ThemeTokens,parents?:ReadonlyMap<string,ThemeTokens>):ThemeTokens=>{const result=resolve_theme({base:input.base,package_theme,user_override:input.user_override,parents,limits:input.limits});for(const error of result.diagnostics)input.report(error);return result.tokens;};
 if(!input.metadata.theme)return resolve();
 const parents=new Map<string,ThemeTokens>();const paths=new Set<string>();let path:string|undefined=input.metadata.theme;let initial:ThemeTokens|undefined;
 while(path){
  if(paths.has(path)||paths.size>=input.limits.max_theme_depth){input.report({code:'theme_depth',message:'Package theme ancestry is cyclic or exceeds its depth limit; using the selected default.',retryable:false});return resolve();}
  paths.add(path);const bytes=await input.content_files.read(input.interface_id,path,input.limits.max_document_bytes,input.signal);if(!bytes.ok){input.report(bytes.error);return resolve();}
  const decoded=decode_theme(bytes.value,input.limits,path);if(!decoded.ok){input.report(decoded.error);return resolve();}
  if(!initial)initial=decoded.value;parents.set(path,decoded.value);path=decoded.value.extends;
 }
 return resolve(initial,parents);
}
