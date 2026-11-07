import type {ActivationPlan,ComponentRegistry,Limits,PackageEffect,Result,ScreenCustomization} from '@smoothie-control/contracts';
import {create_package_coordinator,customize_screen_yaml,decode_manifest,normalize_content_path} from '@smoothie-control/core';
import {failure,success,boundary_error} from '../result';
import type {PackageRepository} from './package_repository';
import type {ActivationStore} from './activation_store';

interface EditConfiguration {limits:Limits;registry?:ComponentRegistry;available_capabilities:readonly string[];new_revision:()=>string}
export interface SavedScreenEdit {readonly revision:string;readonly base_revision:string;readonly previous_revision:string;readonly path:string;readonly bytes:Uint8Array;readonly changed:boolean}
/** Browser authority is IndexedDB content bytes. Originals stay immutable; only complete validated working revisions publish. */
export class ScreenEditService {
 constructor(private readonly repository:PackageRepository,private readonly activations:Pick<ActivationStore,'current'|'publish'>,private readonly configuration:EditConfiguration){}
 async apply(request:{base_revision:string;path:string;customization:ScreenCustomization}):Promise<Result<SavedScreenEdit>>{
  if(this.repository.storage_mode!=='persistent')return failure('edit_not_durable','Screen customization requires persistent content storage.',false);
  const path=normalize_content_path(request.path);if(!path.ok)return path;
  if(path.value==='package.yaml')return failure('edit_invalid','Customize a screen rather than the package manifest.',false);
  try{
   const pointer=await this.activations.current();if(!pointer.ok)return pointer;
   if(!pointer.value)return failure('edit_unavailable','No active interface is available.',false);
   const current_revision=pointer.value.revision;
   const base=await this.repository.revision(request.base_revision),current=await this.repository.revision(current_revision);
   if(!base.ok)return base;if(!current.ok)return current;
   if(!base.value.plan||!current.value.plan||base.value.plan.package_id!==current.value.plan.package_id)return failure('edit_conflict','The active interface changed; reopen customization.',false);
   const manifest=decode_manifest(current.value.manifest_bytes,this.configuration.limits);if(!manifest.ok)return manifest;
   const file=manifest.value.files.find(file=>file.path===path.value);
   if(!file||!(file.media_type.includes('yaml')||/\.ya?ml$/u.test(file.path)))return failure('edit_unavailable','The selected screen is not an editable YAML file.',false);
   const original_bytes=await this.repository.read(request.base_revision,path.value,this.configuration.limits.max_asset_bytes);
   if(!original_bytes.ok)return original_bytes;
   const current_bytes=await this.repository.read(current_revision,path.value,this.configuration.limits.max_asset_bytes);if(!current_bytes.ok)return current_bytes;
   const transformed=customize_screen_yaml({base:original_bytes.value,current:current_bytes.value,customization:request.customization,limits:this.configuration.limits,...(this.configuration.registry?{registry:this.configuration.registry}:{})});
   if(!transformed.ok)return transformed;
   const saved=(revision:string,previous_revision:string,changed:boolean):SavedScreenEdit=>({revision,base_revision:request.base_revision,previous_revision,path:path.value,bytes:transformed.value.bytes.slice(),changed});
   if(!transformed.value.changed)return success(saved(current_revision,current_revision,false));
   const digest=await this.repository.digest(transformed.value.bytes);
   const files=manifest.value.files.map(item=>item.path===path.value?{...item,sha256:digest,byte_length:transformed.value.bytes.length}:item);
   // Manifest metadata is derived. Authored screen bytes, including unrelated comments and formatting, are not reserialized.
   const manifest_bytes=new TextEncoder().encode(JSON.stringify({...manifest.value,files}));
   const revision=this.configuration.new_revision();if(!revision||revision.length>128||revision===current_revision)return failure('edit_invalid','Invalid working revision identity.',false);
   const staged=await this.repository.stage(revision,manifest_bytes);if(!staged.ok)return staged;
   for(const item of files){
    const bytes=item.path===path.value?success(transformed.value.bytes):await this.repository.read(current_revision,item.path,item.byte_length);
    if(!bytes.ok)return bytes;const stored=await this.repository.store_file(revision,item.path,bytes.value);if(!stored.ok)return stored;
   }
   const admitted=create_package_coordinator({limits:this.configuration.limits,available_capabilities:this.configuration.available_capabilities,...(this.configuration.registry?{registry:this.configuration.registry}:{})});if(!admitted.ok)return admitted;
   const coordinator=admitted.value,key={session_id:1,request_id:1};let now_ms=0;
   try{
    let result=coordinator.dispatch({kind:'begin',key,revision,previous_revision:current_revision,manifest_bytes,now_ms:now_ms++});
    if(!result.ok)return result;const pending:PackageEffect[]=[...result.value];let plan:ActivationPlan|undefined;
    while(pending.length){
     const effect=pending.shift()!;
     if(effect.kind==='inspect_file'){
      const bytes=await this.repository.read(revision,effect.path,effect.max_bytes);if(!bytes.ok)return bytes;
      const hash=await this.repository.digest(bytes.value);
      result=coordinator.dispatch({kind:'file_inspected',key,path:effect.path,byte_length:bytes.value.length,sha256:hash,...(effect.include_document_bytes?{document_bytes:bytes.value}:{}),now_ms:now_ms++});
      if(!result.ok)return result;pending.push(...result.value);
     }else if(effect.kind==='publish'){plan=effect.plan;}
     else if(effect.kind==='activation_completed'&&!effect.result.ok)return effect.result;
    }
    if(!plan)return failure('edit_invalid','The working revision did not pass package validation.',false);
    // All candidate checks precede the atomic pointer update: a failed read must not
    // report an unsuccessful edit after it has already changed the active revision.
    const readback=await this.repository.read(revision,path.value,transformed.value.bytes.length);if(!readback.ok)return readback;
    if(await this.repository.digest(readback.value)!==digest)return failure('edit_readback','Saved screen failed its authoritative readback.',false);
    const published=await this.activations.publish(plan,pointer.value.generation);if(!published.ok)return published;
    const completed=coordinator.dispatch({kind:'publication_result',key,result:published,now_ms:now_ms++});if(!completed.ok)return completed;
    return success(saved(revision,current_revision,true));
   }finally{coordinator.dispose();}
  }catch(error){return {ok:false,error:boundary_error(error,'Customize authoritative screen content')};}
 }
}
