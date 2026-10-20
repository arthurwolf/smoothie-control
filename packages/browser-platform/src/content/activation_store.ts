import type { ActivationPlan, Result } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import type { ActivationRecord } from '../storage/browser_database';
import type { PackageRepository } from './package_repository';
/** Publication uses optimistic generation checks inside the authoritative transaction. */
export class ActivationStore {
 private ephemeral_pointer?: ActivationRecord;
 constructor(private readonly repository: PackageRepository) {}
 async current(): Promise<Result<ActivationRecord | undefined>> {
  try {const record=this.repository.storage_mode==='ephemeral'?this.ephemeral_pointer:await this.repository.database.activations.get('current');if(record&&(record.slot!=='current'||typeof record.revision!=='string'||!record.revision||record.revision.length>128||!Number.isSafeInteger(record.generation)||record.generation<1||record.previous_revision!==undefined&&(typeof record.previous_revision!=='string'||record.previous_revision.length>128)))return failure('invalid_activation_record','Stored activation metadata is invalid; import the package again.',false);return success(record);}
  catch (error) { return { ok:false,error:boundary_error(error,'Read activation record') }; }
 }
 async publish(plan: ActivationPlan, expected_generation: number): Promise<Result<void>> {
  try {
   // Hash outside the IDB transaction: WebCrypto promises can otherwise close it early.
   for (const file of plan.files) { const read=await this.repository.read(plan.revision,file.path,file.byte_length);if(!read.ok)return read;if(read.value.byteLength!==file.byte_length || await this.repository.digest(read.value)!==file.sha256)return failure('corrupt_file','Candidate inventory failed publication.',false); }
   const metadata=await this.repository.revision(plan.revision);if(!metadata.ok)return metadata;
   if(await this.repository.digest(metadata.value.manifest_bytes)!==plan.manifest_digest)return failure('corrupt_manifest','Candidate manifest changed.',false);
   if(this.repository.storage_mode==='ephemeral') {
    if((this.ephemeral_pointer?.generation??0)!==expected_generation)return failure('activation_conflict','Another selection changed the active package.');
    if(this.ephemeral_pointer?.revision!==plan.previous_revision)return failure('activation_conflict','Candidate predecessor does not match the selected package.',false);
    if(metadata.value.state!=='staging')return failure('immutable_revision','Only a staged candidate can be published.',false);
    const marked=await this.repository.mark_ephemeral(plan);if(!marked.ok)return marked;
    this.ephemeral_pointer={slot:'current',revision:plan.revision,previous_revision:plan.previous_revision,generation:expected_generation+1};return success(undefined);
   }
   const database=this.repository.database;
   await database.transaction('rw',database.revisions,database.files,database.activations,database.packages,async()=>{
    const current=await database.activations.get('current');
    if((current?.generation??0)!==expected_generation)throw new Error('Activation conflict');
    if(current?.revision!==plan.previous_revision)throw new Error('Activation previous revision mismatch');
    const revision=await database.revisions.get(plan.revision);if(!revision || revision.state!=='staging')throw new Error('Candidate no longer staged');
    for(const file of plan.files){const stored=await database.files.get([plan.revision,file.path]);if(!stored || stored.sha256!==file.sha256 || stored.bytes.byteLength!==file.byte_length)throw new Error('Candidate changed');}
    // Explicit serialization strips arbitrary extra fields from coordinator objects.
    const serialized_plan:ActivationPlan={revision:plan.revision,previous_revision:plan.previous_revision,package_id:plan.package_id,package_version:plan.package_version,manifest_digest:plan.manifest_digest,files:plan.files.map(file=>({path:file.path,byte_length:file.byte_length,sha256:file.sha256,media_type:file.media_type}))};
    await database.revisions.put({revision:revision.revision,state:'active',manifest_bytes:revision.manifest_bytes.slice(),plan:serialized_plan});
    await database.packages.put({package_id:plan.package_id,selected_revision:plan.revision});
    await database.activations.put({slot:'current',revision:plan.revision,previous_revision:plan.previous_revision,generation:expected_generation+1});
   });
   const readback=await this.current();if(!readback.ok)return readback;
   return readback.value?.revision===plan.revision && readback.value.generation===expected_generation+1 ? success(undefined) : failure('publication_readback','Activation changed before durable readback.');
  }catch(error){return {ok:false,error:boundary_error(error,'Publish package; prior revision retained')};}
 }
 /** Explicitly select an already validated immutable revision, including a verified rollback. */
 async select_existing(revision:string,expected_generation:number):Promise<Result<void>>{
  const verified=await this.verify_revision(revision);if(!verified.ok)return verified;if(!verified.value)return failure('invalid_activation','Stored revision failed inventory verification.',false);
  const current=await this.current();if(!current.ok)return current;if(current.value?.revision===revision)return success(undefined);
  try{if(this.repository.storage_mode==='ephemeral'){if((this.ephemeral_pointer?.generation??0)!==expected_generation)return failure('activation_conflict','Active revision changed.');this.ephemeral_pointer={slot:'current',revision,previous_revision:this.ephemeral_pointer?.revision,generation:expected_generation+1};return success(undefined);}
   const database=this.repository.database;await database.transaction('rw',database.activations,database.revisions,database.packages,async()=>{const pointer=await database.activations.get('current');if((pointer?.generation??0)!==expected_generation)throw new Error('Activation conflict');const metadata=await database.revisions.get(revision);if(metadata?.state!=='active'||!metadata.plan)throw new Error('Revision unavailable');await database.activations.put({slot:'current',revision,previous_revision:pointer?.revision,generation:expected_generation+1});await database.packages.put({package_id:metadata.plan.package_id,selected_revision:revision});});
   const readback=await this.current();return readback.ok&&readback.value?.revision===revision&&readback.value.generation===expected_generation+1?success(undefined):failure('publication_readback','Stored selection changed before readback.');
  }catch(error){return {ok:false,error:boundary_error(error,'Select stored revision')};}
 }
 /** Compensate an ordinary host activation failure without overwriting a concurrent selection. */
 async restore_selection(failed_revision:string,previous:ActivationRecord|undefined,expected_generation:number):Promise<Result<void>>{
  try{
   if(this.repository.storage_mode==='ephemeral'){
    if(this.ephemeral_pointer?.revision!==failed_revision||this.ephemeral_pointer.generation!==expected_generation)return failure('activation_conflict','Selection changed before rollback.');
    this.ephemeral_pointer=previous;return success(undefined);
   }
   const previous_metadata=previous?await this.repository.revision(previous.revision):undefined;
   const previous_package_id=previous_metadata?.ok?previous_metadata.value.plan?.package_id:undefined;
   const database=this.repository.database;
   await database.transaction('rw',database.activations,database.packages,async()=>{
    const current=await database.activations.get('current');if(current?.revision!==failed_revision||current.generation!==expected_generation)throw new Error('Selection changed before rollback');
    if(previous)await database.activations.put(previous);else await database.activations.delete('current');
    const packages=await database.packages.toArray();for(const item of packages)if(item.selected_revision===failed_revision){if(previous&&item.package_id===previous_package_id)await database.packages.put({...item,selected_revision:previous.revision});else await database.packages.delete(item.package_id);}
   });return success(undefined);
  }catch(error){return {ok:false,error:boundary_error(error,'Restore previous selection after host activation failure')};}
 }
 private async verify_revision(revision:string):Promise<Result<boolean>>{
  try{const metadata=await this.repository.revision(revision);if(!metadata.ok)return metadata.error.code==='missing_revision'?success(false):metadata;if(metadata.value.state!=='active'||!metadata.value.plan)return success(false);const plan=metadata.value.plan;if(await this.repository.digest(metadata.value.manifest_bytes)!==plan.manifest_digest)return success(false);for(const file of plan.files){const bytes=await this.repository.read(revision,file.path,file.byte_length);if(!bytes.ok)return ['missing_file','unlisted_file','corrupt_file','missing_revision'].includes(bytes.error.code)?success(false):bytes;}return success(true);}
  catch(error){return {ok:false,error:boundary_error(error,'Verify stored revision')};}
 }
 /** Incomplete stages are inactive; metadata recovery never starts the runtime. */
 async recover():Promise<Result<{current?:ActivationRecord;verified:boolean;previous_available:boolean}>>{
  const current=await this.current();if(!current.ok)return current;if(!current.value)return success({verified:false,previous_available:false});
  const verified=await this.verify_revision(current.value.revision);if(!verified.ok)return verified;
  const previous=current.value.previous_revision?await this.verify_revision(current.value.previous_revision):success(false);if(!previous.ok)return previous;
  return success({current:current.value,verified:verified.value,previous_available:previous.value});
 }
}
