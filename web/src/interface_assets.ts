import {normalize_content_path} from '@smoothie-control/core';
import type {Result} from '@smoothie-control/contracts';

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
