import { normalize_content_path } from '@smoothie-control/core';
import type { ActivationPlan, Result } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import type { BrowserDatabase, FileRecord, RevisionRecord } from '../storage/browser_database';
import type { PackageReadLimits } from './source';
/** Revision-pinned immutable files; no filename-only lookup is exposed. */
export class PackageRepository {
 private pins = new Map<string, number>(); private ephemeral = new Map<string, RevisionRecord>(); private memory_files = new Map<string, Map<string, FileRecord>>();
 private mode: 'persistent' | 'ephemeral' = 'persistent'; private disposed = false;
 constructor(readonly database: BrowserDatabase, private readonly limits: PackageReadLimits, private readonly crypto: Crypto) {}
 get storage_mode(): 'persistent' | 'ephemeral' { return this.mode; }
 /** Ephemeral mode is explicit and never represents a successful durable publication. */
 use_ephemeral(): void { this.mode = 'ephemeral'; }
 async digest(bytes: Uint8Array): Promise<string> { const hash = await this.crypto.subtle.digest('SHA-256', bytes.slice().buffer); return [...new Uint8Array(hash)].map(value => value.toString(16).padStart(2,'0')).join(''); }
 async stage(revision: string, manifest_bytes: Uint8Array): Promise<Result<void>> {
  if (this.disposed) return failure('disposed', 'Package storage closed.', false);
  if(manifest_bytes.byteLength>this.limits.max_file_bytes)return failure('manifest_limit','Manifest exceeds host byte limits.',false);
  const record: RevisionRecord = { revision, state: 'staging', manifest_bytes: manifest_bytes.slice() };
  try {
   if (this.mode === 'ephemeral') { if (this.ephemeral.has(revision)) return failure('revision_conflict','Revision already exists.',false); if (this.ephemeral.size >= 4) return failure('memory_limit', 'Ephemeral revision limit reached.'); const retained=[...this.ephemeral.values()].reduce((sum,item)=>sum+item.manifest_bytes.byteLength,0)+[...this.memory_files.values()].reduce((sum,files)=>sum+[...files.values()].reduce((size,file)=>size+file.bytes.byteLength,0),0);if(retained+manifest_bytes.byteLength>this.limits.max_package_bytes)return failure('memory_limit','Complete package does not fit temporary memory.',false);this.ephemeral.set(revision, record); this.memory_files.set(revision, new Map()); }
   else await this.database.revisions.add(record);
   return success(undefined);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Stage package revision') }; }
 }
 async store_file(revision: string, path: string, bytes: Uint8Array): Promise<Result<FileRecord>> {
  if(this.disposed)return failure('disposed','Package storage is closed.',false);
  const normalized = normalize_content_path(path); if (!normalized.ok) return normalized;
  if (bytes.byteLength > this.limits.max_file_bytes) return failure('byte_limit', 'Package file exceeds host limit.', false);
  try {
   const record: FileRecord = { revision, path: normalized.value, bytes: bytes.slice(), sha256: await this.digest(bytes) };if(this.disposed)return failure('disposed','Package write retired during hashing.',false);
   if (this.mode === 'ephemeral') {
    const metadata=this.ephemeral.get(revision);if(metadata?.state!=='staging')return failure('immutable_revision','Only a staging revision accepts files.',false);
    const files = this.memory_files.get(revision); if (!files) return failure('missing_revision','Staging revision is missing.',false);
    const previous=files.get(normalized.value);if(previous&&previous.sha256!==record.sha256)return failure('file_conflict','Staged file changed.',false);
    if(!previous&&files.size>=this.limits.max_files)return failure('file_limit','Package inventory exceeds its file limit.',false);
    if([...files.keys()].some(key=>key!==normalized.value&&key.toLowerCase()===normalized.value.toLowerCase()))return failure('path_collision','Package paths differ only by letter case.',false);
    const total = [...this.ephemeral.values()].reduce((sum,item)=>sum+item.manifest_bytes.byteLength,0)+[...this.memory_files.values()].flatMap(map => [...map.values()]).reduce((sum,file) => sum+file.bytes.byteLength,0);
    if (total - (previous?.bytes.byteLength??0) + bytes.byteLength > this.limits.max_package_bytes) return failure('memory_limit','Complete package does not fit ephemeral storage.',false);
    files.set(normalized.value,record);
   } else await this.database.transaction('rw',this.database.revisions,this.database.files,async () => {
    const revision_record = await this.database.revisions.get(revision); if (!revision_record || revision_record.state !== 'staging') throw new Error('Immutable revision');
    const files = await this.database.files.where('revision').equals(revision).toArray();
    const previous = await this.database.files.get([revision,normalized.value]);
    if ((!previous&&files.length >= this.limits.max_files) || files.reduce((sum,file) => sum+file.bytes.byteLength,0)-(previous?.bytes.byteLength??0)+bytes.byteLength > this.limits.max_package_bytes) throw new DOMException('Package storage limit','QuotaExceededError');
    if(files.some(file=>file.path!==normalized.value&&file.path.toLowerCase()===normalized.value.toLowerCase()))throw new Error('Case-colliding staged file');
    if (previous && previous.sha256 !== record.sha256) throw new Error('Conflicting staged file');
    await this.database.files.put(record);
   });
   return success(record);
  } catch (error) { return { ok: false, error: boundary_error(error,'Store package file') }; }
 }
 async read(revision: string, path: string, max_bytes: number, signal?: AbortSignal): Promise<Result<Uint8Array>> {
  if (!Number.isSafeInteger(max_bytes)||max_bytes<0||max_bytes>this.limits.max_file_bytes)return failure('byte_limit','Invalid package read bound.',false);
  if (this.disposed || signal?.aborted) return failure('cancelled','Package read cancelled.');
  const normalized = normalize_content_path(path); if (!normalized.ok) return normalized;
  try {
   const metadata = await this.revision(revision); if (!metadata.ok) return metadata;if(this.disposed||signal?.aborted)return failure('cancelled','Package read retired during metadata lookup.');
   const allowed = metadata.value.plan?.files.find(file => file.path === normalized.value);
   if (metadata.value.state !== 'staging' && !allowed) return failure('unlisted_file','File is not in this revision inventory.',false);
   const record = this.mode === 'ephemeral' ? this.memory_files.get(revision)?.get(normalized.value) : await this.database.files.get([revision,normalized.value]);
   if (!record) return failure('missing_file','Pinned package file is unavailable.',false);
   if (record.bytes.byteLength > max_bytes) return failure('byte_limit','Stored file exceeds requested limit.',false);
   if (await this.digest(record.bytes) !== record.sha256 || (allowed && (allowed.sha256 !== record.sha256 || allowed.byte_length !== record.bytes.byteLength))) return failure('corrupt_file','Stored file failed its integrity check.',false);
   return signal?.aborted ? failure('cancelled','Package read cancelled.') : success(record.bytes.slice());
  } catch (error) { return { ok: false, error: boundary_error(error,'Read pinned package file') }; }
 }
 async revision(revision: string): Promise<Result<RevisionRecord>> {
  if(this.disposed)return failure('disposed','Revision storage is closed.',false);
  try { const record = this.mode === 'ephemeral' ? this.ephemeral.get(revision) : await this.database.revisions.get(revision); return record ? success(record) : failure('missing_revision','Package revision is unavailable.',false); }
  catch (error) { return { ok: false, error: boundary_error(error,'Read revision metadata') }; }
 }
 /** Slice only after verifying the complete immutable file against its manifest digest. */
 async read_slice(revision:string,path:string,offset:number,max_bytes:number,signal?:AbortSignal):Promise<Result<Uint8Array>>{
  if(!Number.isSafeInteger(offset)||offset<0||!Number.isSafeInteger(max_bytes)||max_bytes<0||max_bytes>this.limits.max_file_bytes)return failure('invalid_slice','Asset slice is outside host bounds.',false);
  const full=await this.read(revision,path,this.limits.max_file_bytes,signal);if(!full.ok)return full;
  if(offset>full.value.byteLength)return failure('invalid_slice','Asset offset exceeds the file length.',false);
  return success(full.value.slice(offset,Math.min(full.value.byteLength,offset+max_bytes)));
 }
 pin(revision: string): () => void { this.pins.set(revision,(this.pins.get(revision) ?? 0)+1); let released=false; return () => { if(released)return;released=true;const count=(this.pins.get(revision)??1)-1;if(count)this.pins.set(revision,count);else this.pins.delete(revision); }; }
 is_pinned(revision: string): boolean { return this.pins.has(revision); }
 async mark_ephemeral(plan: ActivationPlan): Promise<Result<void>> { const record=this.ephemeral.get(plan.revision);if(!record)return failure('missing_revision','Ephemeral revision missing.');this.ephemeral.set(plan.revision,{revision:record.revision,state:'active',manifest_bytes:record.manifest_bytes.slice(),plan});return success(undefined); }
 dispose(): void { this.disposed=true;this.pins.clear();this.memory_files.clear();this.ephemeral.clear(); }
}
