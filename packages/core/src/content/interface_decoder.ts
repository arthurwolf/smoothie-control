import {success,failure,type Bytes,type InterfaceMetadata,type Limits,type Result,type ScreenDefinition,type NodeDefinition} from '@smoothie-control/contracts';
import {is_record} from './validation';
import {read_restricted_yaml} from './yaml_reader';
/** Decode bounded, inert SD installation metadata; package.yaml still owns admission and the home path. */
export function decode_interface_metadata(bytes:Bytes,folder:string,limits:Limits):Result<InterfaceMetadata>{
 if(bytes.byteLength>4096||!/^[a-z][a-z0-9_-]{0,47}$/u.test(folder))return failure('interface_metadata_invalid','Invalid interface folder or metadata size');
 const decoded=read_restricted_yaml(bytes,limits,'interface.yaml');if(!decoded.ok)return decoded;
 const value=decoded.value;
 if(!is_record(value))return failure('interface_metadata_invalid','Interface metadata must be a mapping');
 const {schema_version,id,title,description}=value;
 const text_ok=(text:unknown,max:number):text is string=>typeof text==='string'&&text.trim().length>0&&new TextEncoder().encode(text).length<=max&&!/[\u0000-\u001f\u007f]/u.test(text);
 if(schema_version!=='0.1'||id!==folder||!text_ok(title,80)||!text_ok(description,240)||Object.keys(value).some(key=>!['schema_version','id','title','description'].includes(key)))return failure('interface_metadata_invalid','Interface metadata requires matching id, title and description');
 return success({schema_version,id:folder,title,description});
}

export const INTERFACE_SELECTOR_PATH='shared/device-v1/responsive/interfaces.yaml';
/** A supported installation retains a direct operator escape in every Settings geometry. */
export function valid_interface_settings(screen:ScreenDefinition,target:string=INTERFACE_SELECTOR_PATH):boolean {
 const reachable=(node:NodeDefinition):boolean=>{
  if(node.visible_when!==undefined||node.enabled_when!==undefined||node.bindings?.visible!==undefined||node.bindings?.enabled!==undefined)return false;
  const actions=node.events?.activate;
  if(node.kind==='button'&&actions?.length===1){const action=actions[0]!;if(action.kind==='navigate'&&action.if===undefined&&action.target===target)return true;}
  return node.children?.some(reachable)??false;
 };
 return reachable(screen.root)&&(screen.variants??[]).every(variant=>reachable(variant.root));
}
