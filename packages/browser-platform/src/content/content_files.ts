// External
import { normalize_content_path } from '@smoothie-control/core';
import type { Result } from '@smoothie-control/contracts';
// Ours
import { success, failure, boundary_error } from '../result';
import type { BrowserDatabase, ContentFileRecord } from '../storage/browser_database';
import { parse_interface_id } from './interface_ids';
import type { PackageReadLimits } from './source';

/** One file handed to `replace_interface`. */
export interface ContentFileWrite { readonly path: string; readonly bytes: Uint8Array; }
/** Result of an atomic read-modify-write: the stored bytes afterwards and whether they changed. */
export interface ContentFileUpdate { readonly bytes: Uint8Array; readonly changed: boolean; }
/** Fallback reader for an interface whose source has no complete listing (an HTTP directory); misses are read through it and stored. */
export type RemoteReader = (path: string, max_bytes: number, signal: AbortSignal) => Promise<Result<Uint8Array>>;

/**
 * The browser's single content storage API, mirroring the firmware `ContentFiles`: plain files keyed by
 * `(interface_id, path)`, no revisions, manifests or hashes (plan A9/U10). Persistent mode uses IndexedDB; the explicit
 * ephemeral mode keeps a bounded in-memory map for browsers whose storage is unavailable. Every returned buffer is a copy.
 * `generation(interface_id)` increases on every write so caches keyed by interface id can detect replaced content.
 */
export class ContentFiles {
 private mode: 'persistent' | 'ephemeral' = 'persistent'; private disposed = false;
 private memory = new Map<string, Map<string, ContentFileRecord>>(); private generations = new Map<string, number>(); private remotes = new Map<string, RemoteReader>();
 constructor(readonly database: BrowserDatabase, private readonly limits: PackageReadLimits, private readonly now_ms: () => number = () => Date.now()) {}
 get storage_mode(): 'persistent' | 'ephemeral' { return this.mode; }
 /** Ephemeral mode is explicit and never represents durable storage. */
 use_ephemeral(): void { this.mode = 'ephemeral'; }
 /** Monotonic change counter of one interface's files in this session (0 before any write). */
 generation(interface_id: string): number { return this.generations.get(interface_id) ?? 0; }
 /** Register a read-through source for misses; returns the detach function. */
 attach_remote(interface_id: string, reader: RemoteReader): () => void {
  this.remotes.set(interface_id, reader);
  return () => { if (this.remotes.get(interface_id) === reader) this.remotes.delete(interface_id); };
 }

 /** Read one file; a miss is served by an attached remote reader (and stored) when one exists. */
 async read(interface_id: string, path: string, max_bytes: number, signal?: AbortSignal): Promise<Result<Uint8Array>> {
  if (!Number.isSafeInteger(max_bytes) || max_bytes < 0 || max_bytes > this.limits.max_file_bytes) return failure('byte_limit', 'Invalid content read bound.', false);
  if (this.disposed || signal?.aborted) return failure('cancelled', 'Content read cancelled.');
  const key = this.key(interface_id, path); if (!key.ok) return key;
  try {
   const record = this.mode === 'ephemeral' ? this.memory.get(interface_id)?.get(key.value) : await this.database.content_files.get([interface_id, key.value]);
   if (this.disposed || signal?.aborted) return failure('cancelled', 'Content read cancelled.');
   if (!record) return this.read_remote(interface_id, key.value, max_bytes, signal);
   if (record.bytes.byteLength > max_bytes) return failure('byte_limit', `Content file ${key.value} exceeds the requested limit.`, false);
   return success(record.bytes.slice());
  } catch (error) { return { ok: false, error: boundary_error(error, 'Read interface content file') }; }
 }

 /** Bounded slice of a stored file (plugin asset paging). */
 async read_slice(interface_id: string, path: string, offset: number, max_bytes: number, signal?: AbortSignal): Promise<Result<Uint8Array>> {
  if (!Number.isSafeInteger(offset) || offset < 0 || !Number.isSafeInteger(max_bytes) || max_bytes < 0 || max_bytes > this.limits.max_file_bytes) return failure('invalid_slice', 'Asset slice is outside host bounds.', false);
  const full = await this.read(interface_id, path, this.limits.max_file_bytes, signal); if (!full.ok) return full;
  if (offset > full.value.byteLength) return failure('invalid_slice', 'Asset offset exceeds the file length.', false);
  return success(full.value.slice(offset, Math.min(full.value.byteLength, offset + max_bytes)));
 }

 /** Sorted paths stored for one interface (empty when it has none). */
 async paths(interface_id: string): Promise<Result<readonly string[]>> {
  if (this.disposed) return failure('disposed', 'Content storage is closed.', false);
  if (!parse_interface_id(interface_id)) return failure('invalid_interface_id', 'Invalid interface id.', false);
  try {
   const paths = this.mode === 'ephemeral' ? [...(this.memory.get(interface_id)?.keys() ?? [])] : (await this.database.content_files.where('interface_id').equals(interface_id).primaryKeys()).map(([, path]) => path);
   return success(paths.sort());
  } catch (error) { return { ok: false, error: boundary_error(error, 'List interface content files') }; }
 }

 /** Write or overwrite one file of an interface. */
 async write(interface_id: string, path: string, bytes: Uint8Array): Promise<Result<void>> {
  if (this.disposed) return failure('disposed', 'Content storage is closed.', false);
  const key = this.key(interface_id, path); if (!key.ok) return key;
  if (bytes.byteLength > this.limits.max_file_bytes) return failure('byte_limit', 'Content file exceeds the host limit.', false);
  const record: ContentFileRecord = { interface_id, path: key.value, bytes: bytes.slice(), updated_at: this.now_ms() };
  try {
   if (this.mode === 'ephemeral') {
    const files = this.memory.get(interface_id) ?? new Map<string, ContentFileRecord>();
    const checked = this.check_folder([...files.values()].filter(file => file.path !== key.value).concat(record)); if (!checked.ok) return checked;
    const total = this.memory_bytes() - (files.get(key.value)?.bytes.byteLength ?? 0) + bytes.byteLength;
    if (total > this.limits.max_package_bytes) return failure('memory_limit', 'Content does not fit temporary memory.', false);
    files.set(key.value, record); this.memory.set(interface_id, files);
   } else {
    let refused: Result<void> | undefined;
    await this.database.transaction('rw', this.database.content_files, async () => {
     const existing = await this.database.content_files.where('interface_id').equals(interface_id).toArray();
     const checked = this.check_folder(existing.filter(file => file.path !== key.value).concat(record)); if (!checked.ok) { refused = checked; return; }
     await this.database.content_files.put(record);
    });
    if (refused) return refused;
   }
   this.bump(interface_id); return success(undefined);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Write interface content file') }; }
 }

 /**
  * Replace all files of one interface in a single transaction (an import or re-import of a folder). Callers read every
  * source byte first: WebCrypto or network promises inside an IndexedDB transaction would close it early.
  */
 async replace_interface(interface_id: string, files: readonly ContentFileWrite[]): Promise<Result<void>> {
  if (this.disposed) return failure('disposed', 'Content storage is closed.', false);
  if (!parse_interface_id(interface_id)) return failure('invalid_interface_id', 'Invalid interface id.', false);
  const now = this.now_ms(); const records: ContentFileRecord[] = [];
  for (const file of files) {
   const key = this.key(interface_id, file.path); if (!key.ok) return key;
   if (file.bytes.byteLength > this.limits.max_file_bytes) return failure('byte_limit', `Content file ${key.value} exceeds the host limit.`, false);
   records.push({ interface_id, path: key.value, bytes: file.bytes.slice(), updated_at: now });
  }
  const checked = this.check_folder(records); if (!checked.ok) return checked;
  try {
   if (this.mode === 'ephemeral') {
    const retained = this.memory_bytes() - [...(this.memory.get(interface_id)?.values() ?? [])].reduce((sum, file) => sum + file.bytes.byteLength, 0);
    if (retained + records.reduce((sum, file) => sum + file.bytes.byteLength, 0) > this.limits.max_package_bytes) return failure('memory_limit', 'Interface does not fit temporary memory.', false);
    this.memory.set(interface_id, new Map(records.map(record => [record.path, record])));
   } else await this.database.transaction('rw', this.database.content_files, async () => {
    await this.database.content_files.where('interface_id').equals(interface_id).delete();
    await this.database.content_files.bulkPut(records);
   });
   this.bump(interface_id); return success(undefined);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Replace interface content files') }; }
 }

 /**
  * Atomic read-modify-write of one stored file. `transform` runs synchronously inside the transaction and returns the
  * new bytes, or undefined to leave the file unchanged. Used by screen customization (the stored file is both the base
  * and the current document, as on the device).
  */
 async update(interface_id: string, path: string, transform: (current: Uint8Array) => Result<Uint8Array | undefined>): Promise<Result<ContentFileUpdate>> {
  if (this.disposed) return failure('disposed', 'Content storage is closed.', false);
  const key = this.key(interface_id, path); if (!key.ok) return key;
  const apply = (record: ContentFileRecord | undefined): Result<{ record?: ContentFileRecord; bytes: Uint8Array }> => {
   if (!record) return failure('content_missing', `Content file ${key.value} is not stored for this interface.`, false);
   const next = transform(record.bytes.slice()); if (!next.ok) return next;
   if (!next.value) return success({ bytes: record.bytes.slice() });
   if (next.value.byteLength > this.limits.max_file_bytes) return failure('byte_limit', 'Edited content exceeds the host limit.', false);
   return success({ record: { interface_id, path: key.value, bytes: next.value.slice(), updated_at: this.now_ms() }, bytes: next.value.slice() });
  };
  try {
   let outcome: Result<{ record?: ContentFileRecord; bytes: Uint8Array }> = failure('content_missing', 'Content update did not run.', false);
   if (this.mode === 'ephemeral') {
    outcome = apply(this.memory.get(interface_id)?.get(key.value));
    if (outcome.ok && outcome.value.record) this.memory.get(interface_id)?.set(key.value, outcome.value.record);
   } else await this.database.transaction('rw', this.database.content_files, async () => {
    outcome = apply(await this.database.content_files.get([interface_id, key.value]));
    if (outcome.ok && outcome.value.record) await this.database.content_files.put(outcome.value.record);
   });
   if (!outcome.ok) return outcome;
   const changed = outcome.value.record !== undefined; if (changed) this.bump(interface_id);
   return success({ bytes: outcome.value.bytes, changed });
  } catch (error) { return { ok: false, error: boundary_error(error, 'Update interface content file') }; }
 }

 dispose(): void { this.disposed = true; this.memory.clear(); this.remotes.clear(); }

 private key(interface_id: string, path: string): Result<string> {
  if (!parse_interface_id(interface_id)) return failure('invalid_interface_id', 'Invalid interface id.', false);
  return normalize_content_path(path);
 }
 /** Per-interface limits: file count, total bytes and no case-colliding paths (FAT is case-insensitive). */
 private check_folder(files: readonly ContentFileRecord[]): Result<void> {
  if (files.length > this.limits.max_files) return failure('file_limit', 'Interface has more files than the host limit.', false);
  if (files.reduce((sum, file) => sum + file.bytes.byteLength, 0) > this.limits.max_package_bytes) return failure('byte_limit', 'Interface exceeds the host byte limit.', false);
  const folded = new Set<string>();
  for (const file of files) { const lower = file.path.toLocaleLowerCase('en-US'); if (folded.has(lower)) return failure('path_collision', 'Interface paths differ only by letter case.', false); folded.add(lower); }
  return success(undefined);
 }
 private memory_bytes(): number { let total = 0; for (const files of this.memory.values()) for (const file of files.values()) total += file.bytes.byteLength; return total; }
 private bump(interface_id: string): void { this.generations.set(interface_id, this.generation(interface_id) + 1); }
 private async read_remote(interface_id: string, path: string, max_bytes: number, signal?: AbortSignal): Promise<Result<Uint8Array>> {
  const remote = this.remotes.get(interface_id);
  if (!remote) return failure('content_missing', `Content file ${path} is not stored for this interface.`, false);
  const fetched = await remote(path, max_bytes, signal ?? new AbortController().signal); if (!fetched.ok) return fetched;
  // Read-through caching is best effort: a failed store still returns the fetched bytes.
  await this.write(interface_id, path, fetched.value);
  return success(fetched.value.slice());
 }
}
