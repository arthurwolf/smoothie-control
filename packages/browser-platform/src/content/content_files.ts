// External
import { normalize_content_path, type ScreenParameterIdentity } from '@smoothie-control/core';
import type { Result } from '@smoothie-control/contracts';
// Ours
import { success, failure, boundary_error } from '../result';
import type { BrowserDatabase, ContentFileRecord, ScreenOverrideRevision } from '../storage/browser_database';
import { ContentNameIndex, store_content_file } from '../storage/content_budget';
import { parse_interface_id } from './interface_ids';
import type { PackageReadLimits } from './source';

/** One file handed to `replace_interface`. */
export interface ContentFileWrite { readonly path: string; readonly bytes: Uint8Array; }
/** Result of an atomic read-modify-write: the stored bytes afterwards and whether they changed. */
export interface ContentFileUpdate { readonly bytes: Uint8Array; readonly changed: boolean; }
/** Base source and dependency snapshots captured during preview compilation. */
export interface ScreenEditPublication {
 readonly interface_id: string;
 readonly source: ContentFileWrite;
 readonly dependencies: readonly ContentFileWrite[];
 readonly candidate: Uint8Array;
 readonly override?: { readonly identity: ScreenParameterIdentity; readonly expected_edit_id?: string };
}
/** Receives the new bytes of an edited file after they are stored (the SD folder an interface was opened from). */
export type ContentMirror = (path: string, bytes: Uint8Array) => Promise<void>;
/** Fallback reader for an interface whose source has no complete listing (an HTTP directory); misses are read through it and stored. */
export type RemoteReader = (path: string, max_bytes: number, signal: AbortSignal) => Promise<Result<Uint8Array>>;

interface RemoteBinding {
 readonly reader: RemoteReader;
 readonly lifetime: AbortController;
 readonly pending: Map<string, { signal: AbortSignal | undefined; result: Promise<Result<Uint8Array>> }>;
}
interface MissingFile {
 interface_id: string;
 path: string;
 max_bytes: number;
 remote: RemoteBinding;
 owner: AbortSignal;
}

/**
 * The browser's single content storage API, mirroring the firmware `ContentFiles`: plain files keyed by
 * `(interface_id, path)`, no revisions, manifests or hashes (plan A9/U10). Persistent mode uses IndexedDB; the explicit
 * ephemeral mode keeps a bounded in-memory map for browsers whose storage is unavailable. Every returned buffer is a copy.
 * `generation(interface_id)` increases on every write so caches keyed by interface id can detect replaced content.
 */
export class ContentFiles {
 private mode: 'persistent' | 'ephemeral' = 'persistent'; private disposed = false;
 private retain_active_only = false;
 private memory = new Map<string, Map<string, ContentFileRecord>>(); private generations = new Map<string, number>(); private remotes = new Map<string, RemoteBinding>();
 private memory_total = 0;
 private readonly stored_names = new ContentNameIndex();
 private memory_names?: { owner: Map<string, ContentFileRecord>; names: Set<string> };
 private file_versions = new Map<string, { base: number; paths: Map<string, number> }>();
 private mirrors = new Map<string, ContentMirror>();
 constructor(readonly database: BrowserDatabase, private readonly limits: PackageReadLimits, private readonly now_ms: () => number = () => Date.now()) {}
 get storage_mode(): 'persistent' | 'ephemeral' { return this.mode; }
 /** Ephemeral mode is explicit and never represents durable storage. */
 use_ephemeral(options?: { retain_only_active?: boolean }): void {
  this.stored_names.clear(); this.mode = 'ephemeral';
  this.retain_active_only = options?.retain_only_active === true;
 }
 /** Only a trusted host that explicitly opts into disposable complete packages may discard old imports. */
 get active_only_ephemeral(): boolean { return this.mode === 'ephemeral' && this.retain_active_only; }
 /** Called after activation succeeds or rolls back, never before the previous package is no longer needed. */
 retain_ephemeral_interface(interface_id: string | undefined): void {
  if (!this.active_only_ephemeral || this.disposed) return;
  for (const [id, files] of this.memory) {
   if (id === interface_id) continue;
   for (const file of files.values()) this.memory_total -= file.bytes.byteLength;
   if (this.memory_names?.owner === files) this.memory_names = undefined;
   this.detach(id);
   this.mirrors.delete(id);
   this.memory.delete(id);
   this.bump(id);
  }
 }
 /** Monotonic change counter of one interface's files in this session (0 before any write). */
 generation(interface_id: string, path?: string): number {
  if (path === undefined) return this.generations.get(interface_id) ?? 0;
  const versions = this.file_versions.get(interface_id);
  return versions?.paths.get(path) ?? versions?.base ?? 0;
 }
 /** Register a read-through source for misses; returns the detach function. */
 attach_remote(interface_id: string, reader: RemoteReader): () => void {
  this.detach(interface_id);
  const binding: RemoteBinding = { reader, lifetime: new AbortController(), pending: new Map() };
  this.remotes.set(interface_id, binding);
  return () => { if (this.remotes.get(interface_id) === binding) this.detach(interface_id); };
 }

 /**
  * Replace (or with undefined detach) the mirror of one interface. It is called for screen edits and their undo, not for
  * imports or per-parameter overrides (which exist only in this browser). It reports its own failures.
  */
 attach_mirror(interface_id: string, mirror: ContentMirror | undefined): void {
  if (mirror) this.mirrors.set(interface_id, mirror); else this.mirrors.delete(interface_id);
 }

 /** Read one file; a miss is served by an attached remote reader (and stored) when one exists. */
 read(interface_id: string, path: string, max_bytes: number, signal?: AbortSignal): Promise<Result<Uint8Array>> {
  return this.read_bytes(interface_id, path, max_bytes, signal);
 }

 /** Validate stored dependencies without handing out file buffers. A local
  * package uses one consistent transaction. Network misses must be resolved
  * outside a transaction so they can be stored without blocking writers. */
 async check_required(input: {
  interface_id: string; paths: readonly string[]; max_bytes: number; signal: AbortSignal;
 }): Promise<Result<void>> {
  const { interface_id, paths, max_bytes, signal } = input;
  if (this.disposed || signal.aborted) return failure('cancelled', 'Content read cancelled.');
  if (!Number.isSafeInteger(max_bytes) || max_bytes < 0 || max_bytes > this.limits.max_file_bytes) {
   return failure('byte_limit', 'Invalid content read bound.', false);
  }
  if (!paths.length) return success(undefined);
  const remote = this.remotes.get(interface_id);
  const memory = this.mode === 'ephemeral';
  const retired = (): boolean => this.disposed || signal.aborted || this.remotes.get(interface_id) !== remote;
  const inspect = async (): Promise<Result<void>> => {
   // Each record can be as large as the entire image budget. Retain one
   // at a time, checking in manifest order so the first failure is stable.
   for (const path of paths) {
    if (retired()) return failure('cancelled', 'Content source changed during validation.');
    const result = await this.read_bytes(interface_id, path, max_bytes, signal, 'validate');
    if (!result.ok) return result;
   }
   return success(undefined);
  };
  try {
   return memory || remote ? await inspect() : await this.database.transaction('r', this.database.content_files, inspect);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Check required interface files') }; }
 }

 /** Stored records stay private. Copy only the requested range at the storage boundary. */
 private async read_bytes(interface_id: string, path: string, max_bytes: number, signal?: AbortSignal, offset?: number | 'validate'): Promise<Result<Uint8Array>> {
  const file_limit = typeof offset === 'number' ? this.limits.max_file_bytes : max_bytes;
  if (!Number.isSafeInteger(file_limit) || file_limit < 0 || file_limit > this.limits.max_file_bytes) return failure('byte_limit', 'Invalid content read bound.', false);
  if (this.disposed || signal?.aborted) return failure('cancelled', 'Content read cancelled.');
  const key = this.key(interface_id, path); if (!key.ok) return key;
  try {
   const owner = this.remotes.get(interface_id);
   const record = this.mode === 'ephemeral' ? this.memory.get(interface_id)?.get(key.value) : await this.database.content_files.get([interface_id, key.value]);
   if (this.disposed || signal?.aborted || owner !== this.remotes.get(interface_id)) return failure('cancelled', 'Content read cancelled.');
   const result = record ? success(record.bytes) : await this.read_remote(interface_id, key.value, file_limit, signal);
   if (!result.ok) return result;
   const bytes = result.value;
   if (bytes.byteLength > file_limit) return failure('byte_limit', `Content file ${key.value} exceeds the requested limit.`, false);
   // Validation alone borrows the private result. No buffer escapes check_required.
   if (offset === 'validate') return result;
   if (offset === undefined) return success(new Uint8Array(bytes));
   if (offset > bytes.byteLength) return failure('invalid_slice', 'Asset offset exceeds the file length.', false);
   return success(new Uint8Array(bytes.subarray(offset, offset + max_bytes)));
  } catch (error) { return { ok: false, error: boundary_error(error, 'Read interface content file') }; }
 }

 /** Bounded slice of a stored file (plugin asset paging). */
 async read_slice(interface_id: string, path: string, offset: number, max_bytes: number, signal?: AbortSignal): Promise<Result<Uint8Array>> {
  if (!Number.isSafeInteger(offset) || offset < 0 || !Number.isSafeInteger(max_bytes) || max_bytes < 0 || max_bytes > this.limits.max_file_bytes) return failure('invalid_slice', 'Asset slice is outside host bounds.', false);
  return this.read_bytes(interface_id, path, max_bytes, signal, offset);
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
  const saved = await this.save({ interface_id, path: key.value, bytes: new Uint8Array(bytes), updated_at: this.now_ms() });
  return saved.ok ? success(undefined) : saved;
 }

 /** A conditional cache insert returns the existing record when a writer won the race. */
 private async save(record: ContentFileRecord, retired?: () => boolean): Promise<Result<ContentFileRecord | undefined>> {
  const { interface_id, path, bytes } = record;
  try {
   if (this.mode === 'ephemeral') {
    const files = this.memory.get(interface_id) ?? new Map<string, ContentFileRecord>();
    const prior = files.get(path);
    if (retired && prior) return success(prior);
    if (!prior) {
     if (files.size >= this.limits.max_files) return failure('file_limit', 'Interface has more files than the host limit.', false);
     if (this.memory_names?.owner !== files) {
      this.memory_names = { owner: files, names: new Set(Array.from(files.keys(), name => name.toLowerCase())) };
     }
     if (this.memory_names.names.has(path.toLowerCase())) return failure('path_collision', 'Interface paths differ only by letter case.', false);
    }
    const total = this.memory_total - (prior?.bytes.byteLength ?? 0) + bytes.byteLength;
    if (total > this.limits.max_package_bytes) return failure('memory_limit', 'Content does not fit temporary memory.', false);
    this.memory_total = total;
    files.set(path, record);
    if (!prior) this.memory_names?.names.add(path.toLowerCase());
    this.memory.set(interface_id, files);
   } else {
    const { content_files, content_totals } = this.database;
    const saved = await this.database.transaction('rw', [content_files, content_totals], async () => {
     const prior = await content_files.get([interface_id, path]);
     if (retired && prior) return success(prior);
     const stored = await store_content_file(this.database, { prior, record, limits: this.limits, retired, index: this.stored_names });
     return stored.ok ? success(undefined) : stored;
    });
    if (!saved.ok || saved.value) return saved;
   }
   // Filling a previously absent file must not retire the decode that requested it.
   this.bump(interface_id, retired ? null : path);
   return success(undefined);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Write interface content file') }; }
 }

 /**
  * Replace all files of one interface in a single transaction (an import or re-import of a folder). Callers read every
  * source byte first: WebCrypto or network promises inside an IndexedDB transaction would close it early.
  */
 async replace_interface(interface_id: string, files: readonly ContentFileWrite[]): Promise<Result<void>> {
  if (this.disposed) return failure('disposed', 'Content storage is closed.', false);
  if (!parse_interface_id(interface_id)) return failure('invalid_interface_id', 'Invalid interface id.', false);
  if (files.length > this.limits.max_files) return failure('file_limit', 'Interface has more files than the host limit.', false);
  let total = 0;
  for (const file of files) {
   total += file.bytes.byteLength;
   if (total > this.limits.max_package_bytes) return failure('byte_limit', 'Interface exceeds the host byte limit.', false);
  }
  const now = this.now_ms(); const records: ContentFileRecord[] = [];
  for (const file of files) {
   const key = this.key(interface_id, file.path); if (!key.ok) return key;
   if (file.bytes.byteLength > this.limits.max_file_bytes) return failure('byte_limit', `Content file ${key.value} exceeds the host limit.`, false);
   records.push({ interface_id, path: key.value, bytes: new Uint8Array(file.bytes), updated_at: now });
  }
  const checked = this.check_folder(records); if (!checked.ok) return checked;
  try {
   if (this.mode === 'ephemeral') {
    let retained = this.memory_total;
    for (const file of this.memory.get(interface_id)?.values() ?? []) retained -= file.bytes.byteLength;
    if (retained + total > this.limits.max_package_bytes) return failure('memory_limit', 'Interface does not fit temporary memory.', false);
    if (this.memory_names?.owner === this.memory.get(interface_id)) this.memory_names = undefined;
    this.memory.set(interface_id, new Map(records.map(record => [record.path, record])));
    this.memory_total = retained + total;
   } else {
    const { content_files, content_totals, screen_edit_undo, screen_overrides } = this.database;
    const replaced = await this.database.transaction('rw', [content_files, content_totals, screen_edit_undo, screen_overrides], async () => {
     const incoming = new Map(records.map(record => [record.path, record]));
     const undo_records = await screen_edit_undo.where('interface_id').equals(interface_id).toArray();
     for (const undo of undo_records) {
      const current = await content_files.get([interface_id, undo.path]);
      const replacement = incoming.get(undo.path);
      if (!current || current.edit_id !== undo.edit_id) continue;
      if (!replacement || (!same_bytes(replacement.bytes, undo.prior.bytes) && !same_bytes(replacement.bytes, current.bytes))) {
       return failure('edit_conflict', `Package update would replace the edited screen ${undo.path}. Undo the saved edit or keep the current package.`, false);
      }
      incoming.set(undo.path, current);
     }
     const override_keys = await screen_overrides.where('interface_id').equals(interface_id).primaryKeys();
     for (const [, path] of override_keys) {
      if (!incoming.has(path)) {
       return failure('edit_conflict', `Package update would remove the screen ${path} with a saved version edit.`, false);
      }
     }
     const merged = [...incoming.values()];
     const admitted = this.check_folder(merged); if (!admitted.ok) return admitted;
     await content_files.where('interface_id').equals(interface_id).delete();
     await content_files.bulkPut(merged);
     await content_totals.put({ interface_id, files: merged.length,
      bytes: merged.reduce((total, file) => total + file.bytes.byteLength, 0) });
     return success(undefined);
    });
    if (!replaced.ok) return replaced;
   }
   this.detach(interface_id);
   this.bump(interface_id); return success(undefined);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Replace interface content files') }; }
 }

 /** Atomically check captured files and publish admitted base or scoped source with durable undo. */
 async publish_screen_edit(request: ScreenEditPublication): Promise<Result<string>> {
  if (this.disposed || this.mode !== 'persistent') return failure('edit_not_durable', 'Screen editing requires open persistent storage.', false);
  const { interface_id } = request;
  const path = this.key(interface_id, request.source.path); if (!path.ok) return path;
  if (request.candidate.byteLength > this.limits.max_file_bytes) return failure('byte_limit', 'Edited content exceeds the host limit.', false);
  const snapshots = new Map<string, Uint8Array>();
  for (const file of [...request.dependencies, request.source]) {
   const key = this.key(interface_id, file.path); if (!key.ok) return key;
   const previous = snapshots.get(key.value);
   if (previous && !same_bytes(previous, file.bytes)) return failure('edit_conflict', 'The preview used inconsistent source revisions.');
   if (!previous) snapshots.set(key.value, new Uint8Array(file.bytes));
  }
  const bytes = new Uint8Array(request.candidate);
  const scope = request.override && { ...request.override, identity: { ...request.override.identity } };
  try {
   const edit_id = crypto.randomUUID();
   const { content_files, content_totals, screen_edit_undo, screen_overrides } = this.database;
   const result = await this.database.transaction('rw', [content_files, content_totals, screen_edit_undo, screen_overrides], async () => {
    const keys = Array.from(snapshots.keys(), (name): [string, string] => [interface_id, name]);
    const dependencies = await content_files.bulkGet(keys);
    const by_path = new Map<string, ContentFileRecord>();
    for (const file of dependencies) if (file) by_path.set(file.path, file);
    const prior = by_path.get(path.value);
    if (!prior) return failure('edit_conflict', 'The screen source is no longer stored.');
    for (const [dependency, expected] of snapshots) {
     const current = by_path.get(dependency);
     if (!current || !same_bytes(current.bytes, expected)) return failure('edit_conflict', 'The screen or one of its dependencies changed.');
    }
    if (scope) {
     const identity = scope.identity;
     const key: [string, string, string] = [interface_id, path.value, identity.tuple_sha256];
     const previous = await screen_overrides.get(key);
     if (previous?.edit_id !== scope.expected_edit_id ||
         (previous && previous.identity.canonical_tuple !== identity.canonical_tuple))
      return failure('edit_conflict', 'The saved override changed or its parameter tuple did not match.');
     const previous_bytes = previous && override_matches(previous, prior.bytes, identity) ? previous.bytes : prior.bytes;
     if (same_bytes(previous_bytes, bytes)) return failure('edit_unchanged', 'The candidate matches the current source.', false);
     const retained = await screen_overrides.where('interface_id').equals(interface_id).toArray();
     const budget_bytes = retained.reduce((total, row) => total + revision_size(row) + revision_size(row.prior), 0)
      - revision_size(previous?.prior) + prior.bytes.byteLength + bytes.byteLength;
     if (budget_bytes > this.limits.max_package_bytes || (!previous && retained.length >= this.limits.max_files))
      return failure('byte_limit', 'Saved overrides exceed the interface storage limit.', false);
     const backup = previous && { identity: previous.identity, bytes: previous.bytes, base: previous.base, edit_id: previous.edit_id };
     await screen_overrides.put({ interface_id, path: path.value, tuple_sha256: identity.tuple_sha256,
      identity, edit_id, bytes, base: prior.bytes, prior: backup });
     return success(edit_id);
    }
    if (same_bytes(prior.bytes, bytes)) return failure('edit_unchanged', 'The candidate matches the current source.', false);
    const record = { interface_id, path: path.value, bytes, edit_id, updated_at: this.now_ms() };
    const saved = await store_content_file(this.database, { prior, record, limits: this.limits });
    if (!saved.ok) return saved;
    await screen_edit_undo.put({ interface_id, path: path.value, edit_id, prior });
    return success(edit_id);
   });
   if (result.ok) { this.bump(interface_id, scope ? null : path.value); if (!scope) await this.mirrors.get(interface_id)?.(path.value, bytes.slice()); }
   return result;
  } catch (error) { return { ok: false, error: boundary_error(error, 'Publish screen edit') }; }
 }

 /** Read an override against a captured base. Stale rows remain available for a reviewed replacement. */
 async resolve_screen_override(request: { interface_id: string; source: ContentFileWrite; identity: ScreenParameterIdentity }): Promise<Result<{ state: 'absent' } | { state: 'stale'; edit_id: string } | { state: 'active'; edit_id: string; bytes: Uint8Array }>> {
  if (this.disposed) return failure('disposed', 'Content storage is closed.', false);
  const { interface_id, source, identity } = request;
  const path = this.key(interface_id, source.path); if (!path.ok) return path;
  if (this.mode !== 'persistent') return success({ state: 'absent' });
  try {
   const row = await this.database.screen_overrides.get([interface_id, path.value, identity.tuple_sha256]);
   if (!row) return success({ state: 'absent' });
   if (row.identity.canonical_tuple !== identity.canonical_tuple) return failure('edit_conflict', 'The stored parameter tuple does not match its key.');
   if (!override_matches(row, source.bytes, identity)) return success({ state: 'stale', edit_id: row.edit_id });
   return success({ state: 'active', edit_id: row.edit_id, bytes: row.bytes.slice() });
  } catch (error) { return { ok: false, error: boundary_error(error, 'Resolve screen override') }; }
 }

 /** Restore the previous override or its absence, conditional on the current base and saved edit. */
 async undo_screen_override(request: { interface_id: string; path: string; edit_id: string; identity: ScreenParameterIdentity }): Promise<Result<void>> {
  if (this.disposed || this.mode !== 'persistent') return failure('edit_not_durable', 'Screen editing requires open persistent storage.', false);
  const { interface_id, edit_id, identity } = request;
  const path = this.key(interface_id, request.path); if (!path.ok) return path;
  const key: [string, string, string] = [interface_id, path.value, identity.tuple_sha256];
  try {
   const { content_files, screen_overrides } = this.database;
   const result = await this.database.transaction('rw', [content_files, screen_overrides], async () => {
    const row = await screen_overrides.get(key);
    const base = await content_files.get([interface_id, path.value]);
    if (!row || !base || row.edit_id !== edit_id || !override_matches(row, base.bytes, identity))
     return failure('edit_conflict', 'This override or its base is no longer current.');
    if (row.prior) await screen_overrides.put({ ...row.prior, interface_id, path: path.value, tuple_sha256: identity.tuple_sha256 });
    else await screen_overrides.delete(key);
    return success(undefined);
   });
   if (result.ok) this.bump(interface_id, null);
   return result;
  } catch (error) { return { ok: false, error: boundary_error(error, 'Undo screen override') }; }
 }

 /** Restore the previous source only while the exact published edit is current. */
 async undo_screen_edit(request: { interface_id: string; path: string; edit_id: string }): Promise<Result<void>> {
  if (this.disposed || this.mode !== 'persistent') return failure('edit_not_durable', 'Screen editing requires open persistent storage.', false);
  const { interface_id, edit_id } = request;
  const path = this.key(interface_id, request.path); if (!path.ok) return path;
  const key: [string, string] = [interface_id, path.value];
  try {
   const { content_files, content_totals, screen_edit_undo } = this.database;
   let restored: Uint8Array | undefined;
   const result = await this.database.transaction('rw', [content_files, content_totals, screen_edit_undo], async () => {
    const undo = await screen_edit_undo.get(key);
    const current = await content_files.get(key);
    if (!undo || undo.edit_id !== edit_id || current?.edit_id !== edit_id) return failure('edit_conflict', 'This edit is no longer the current saved screen.');
    const saved = await store_content_file(this.database, { prior: current, record: undo.prior, limits: this.limits });
    if (!saved.ok) return saved;
    restored = undo.prior.bytes;
    await screen_edit_undo.delete(key);
    return success(undefined);
   });
   if (result.ok) { this.bump(interface_id, path.value); if (restored) await this.mirrors.get(interface_id)?.(path.value, restored.slice()); }
   return result;
  } catch (error) { return { ok: false, error: boundary_error(error, 'Undo screen edit') }; }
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
   const next = transform(new Uint8Array(record.bytes)); if (!next.ok) return next;
   if (!next.value || same_bytes(next.value, record.bytes)) return success({ bytes: new Uint8Array(record.bytes) });
   if (next.value.byteLength > this.limits.max_file_bytes) return failure('byte_limit', 'Edited content exceeds the host limit.', false);
   // A Buffer slice can alias its parent. Separate the caller's bytes,
   // the saved record and the result even for a view into a larger buffer.
   const bytes = new Uint8Array(next.value);
   return success({ record: { interface_id, path: key.value, bytes, updated_at: this.now_ms() }, bytes: bytes.slice() });
  };
  try {
   let outcome: Result<{ record?: ContentFileRecord; bytes: Uint8Array }> = failure('content_missing', 'Content update did not run.', false);
   if (this.mode === 'ephemeral') {
    const prior = this.memory.get(interface_id)?.get(key.value);
    outcome = apply(prior);
    if (prior && outcome.ok && outcome.value.record) {
     const total = this.memory_total - prior.bytes.byteLength + outcome.value.record.bytes.byteLength;
     if (total > this.limits.max_package_bytes) return failure('memory_limit', 'Content does not fit temporary memory.', false);
     this.memory.get(interface_id)?.set(key.value, outcome.value.record);
     this.memory_total = total;
    }
   } else await this.database.transaction('rw', [this.database.content_files, this.database.content_totals, this.database.screen_edit_undo], async () => {
    const { content_files, screen_edit_undo } = this.database;
    const prior = await content_files.get([interface_id, key.value]);
    outcome = apply(prior);
    if (prior && outcome.ok && outcome.value.record) {
     const edit_id = crypto.randomUUID();
     const record = { ...outcome.value.record, edit_id };
     const saved = await store_content_file(this.database, { prior, record, limits: this.limits });
     if (!saved.ok) { outcome = saved; return; }
     await screen_edit_undo.put({ interface_id, path: key.value, edit_id, prior });
    }
   });
   if (!outcome.ok) return outcome;
   const changed = outcome.value.record !== undefined;
   if (changed) { this.bump(interface_id, key.value); await this.mirrors.get(interface_id)?.(key.value, outcome.value.bytes.slice()); }
   return success({ bytes: outcome.value.bytes, changed });
  } catch (error) { return { ok: false, error: boundary_error(error, 'Update interface content file') }; }
 }

 dispose(): void {
  this.disposed = true;
  this.memory.clear();
  this.file_versions.clear();
  this.stored_names.clear();
  this.memory_names = undefined;
  this.memory_total = 0;
  for (const id of this.remotes.keys()) this.detach(id);
  this.mirrors.clear();
 }

 private key(interface_id: string, path: string): Result<string> {
  if (!parse_interface_id(interface_id)) return failure('invalid_interface_id', 'Invalid interface id.', false);
  return normalize_content_path(path);
 }
 /** Per-interface limits: file count, total bytes and no case-colliding paths (FAT is case-insensitive). */
 private check_folder(files: readonly ContentFileRecord[]): Result<void> {
  if (files.length > this.limits.max_files) return failure('file_limit', 'Interface has more files than the host limit.', false);
  if (files.reduce((sum, file) => sum + file.bytes.byteLength, 0) > this.limits.max_package_bytes) return failure('byte_limit', 'Interface exceeds the host byte limit.', false);
  const folded = new Set<string>();
  for (const file of files) { const lower = file.path.toLowerCase(); if (folded.has(lower)) return failure('path_collision', 'Interface paths differ only by letter case.', false); folded.add(lower); }
  return success(undefined);
 }
 /** Omit the path for a whole-folder replacement. Null denotes a change
  * to the inventory or an override without replacing an existing source. */
 private bump(interface_id: string, path?: string | null): void {
  const next = this.generation(interface_id) + 1;
  this.generations.set(interface_id, next);
  if (path === null) return;
  if (path === undefined) {
   this.file_versions.set(interface_id, { base: next, paths: new Map() });
   return;
  }
  let versions = this.file_versions.get(interface_id);
  if (!versions) {
   versions = { base: 0, paths: new Map() };
   this.file_versions.set(interface_id, versions);
  }
  versions.paths.set(path, next);
 }
 /** The caller receives a private copy. Coalesce only readers with the same
  * cancellation owner and byte limit, so an abort never cancels another owner. */
 private async read_remote(interface_id: string, path: string, max_bytes: number, signal?: AbortSignal): Promise<Result<Uint8Array>> {
  const remote = this.remotes.get(interface_id);
  if (!remote) {
   const message = path.startsWith('shared/')
    ? `Shared file ${path} is missing. Import the package with its shared folder, or select the bundled interface.`
    : `Content file ${path} is not stored for this interface.`;
   return failure('content_missing', message, false);
  }
  const key = `${max_bytes}:${path}`;
  const active = remote.pending.get(key);
  if (active && active.signal === signal) return active.result;
  // The caller can cancel its own work. Detaching the source cancels all
  // its readers, including those that supplied their own cancellation signal.
  const owner = signal ? AbortSignal.any([signal, remote.lifetime.signal]) : remote.lifetime.signal;
  const result = this.fetch_missing({ interface_id, path, max_bytes, remote, owner });
  if (active || remote.pending.size >= 64) return result;
  remote.pending.set(key, { signal, result });
  try { return await result; }
  finally { remote.pending.delete(key); }
 }

 /** Publish only an absent member. An edit that finishes during a fetch wins. */
 private async fetch_missing(request: MissingFile): Promise<Result<Uint8Array>> {
  const { interface_id, path, max_bytes, remote, owner } = request;
  const retired = (): boolean => this.disposed || owner.aborted || this.remotes.get(interface_id) !== remote;
  let fetched: Result<Uint8Array>;
  try {
   fetched = await remote.reader(path, max_bytes, owner);
  } catch (error) {
   if (retired()) return failure('cancelled', 'Content source changed during the read.');
   return { ok: false, error: boundary_error(error, 'Read remote interface content') };
  }
  if (retired()) return failure('cancelled', 'Content source changed during the read.');
  if (!fetched.ok) return fetched;
  if (fetched.value.byteLength > max_bytes) return failure('byte_limit', `Content file ${path} exceeds the requested limit.`, false);
  const record = { interface_id, path, bytes: new Uint8Array(fetched.value), updated_at: this.now_ms() };
  const cached = await this.save(record, retired);
  if (retired()) return failure('cancelled', 'Content source changed during the read.');
  // A full cache must not prevent an otherwise valid read. A name conflict
  // would give the browser a different view from the case-insensitive card.
  if (!cached.ok && ['path_collision', 'content_invalid', 'cancelled'].includes(cached.error.code)) return cached;
  return cached.ok && cached.value ? success(cached.value.bytes) : success(record.bytes);
 }

 private detach(interface_id: string): void {
  const binding = this.remotes.get(interface_id);
  if (!binding) return;
  this.remotes.delete(interface_id);
  binding.lifetime.abort();
  binding.pending.clear();
 }
}

/** Compare source snapshots without asynchronous work inside the storage transaction. */
export function same_bytes(left: Uint8Array, right: Uint8Array): boolean {
 if (left === right) return true;
 if (left.length !== right.length) return false;
 for (let index = 0; index < left.length; ++index) {
  if (left[index] !== right[index]) return false;
 }
 return true;
}

/** A matching key alone never activates an override. */
function override_matches(revision: ScreenOverrideRevision, base: Uint8Array, identity: ScreenParameterIdentity): boolean {
 return revision.identity.canonical_tuple === identity.canonical_tuple
  && revision.identity.schema_sha256 === identity.schema_sha256 && same_bytes(revision.base, base);
}

/** Count source bytes kept by one current or historical override. */
function revision_size(revision?: ScreenOverrideRevision): number {
 return revision ? revision.bytes.byteLength + revision.base.byteLength : 0;
}
