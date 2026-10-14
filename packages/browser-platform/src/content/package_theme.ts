import type { Limits, PackageManifest, ScError, ThemeTokens } from '@smoothie-control/contracts';
import { decode_theme, resolve_theme } from '@smoothie-control/core';
import type { PackageRepository } from './package_repository';
/** Resolve only token dictionaries; screen-specific theme choice remains core-owned. */
export async function load_package_theme(input:{repository:PackageRepository;revision:string;manifest:PackageManifest;base:ThemeTokens;limits:Limits;signal:AbortSignal;report:(error:ScError)=>void}):Promise<ThemeTokens>{
 if(!input.manifest.theme)return input.base;
 const parents=new Map<string,ThemeTokens>();const paths=new Set<string>();let path:string|undefined=input.manifest.theme;let initial:ThemeTokens|undefined;
 while(path){
  if(paths.has(path)||paths.size>=input.limits.max_theme_depth){input.report({code:'theme_depth',message:'Package theme ancestry is cyclic or exceeds its depth limit; using the selected default.',retryable:false});return input.base;}
  paths.add(path);const bytes=await input.repository.read(input.revision,path,input.limits.max_document_bytes,input.signal);if(!bytes.ok){input.report(bytes.error);return input.base;}
  const decoded=decode_theme(bytes.value,input.limits,path);if(!decoded.ok){input.report(decoded.error);return input.base;}
  if(!initial)initial=decoded.value;parents.set(path,decoded.value);path=decoded.value.extends;
 }
 const resolved=resolve_theme({base:input.base,package_theme:initial,parents,limits:input.limits});for(const error of resolved.diagnostics)input.report(error);return resolved.tokens;
}
