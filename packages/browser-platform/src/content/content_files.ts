// External
import { normalize_content_path, type ScreenParameterIdentity } from '@smoothie-control/core';
import type { Result } from '@smoothie-control/contracts';
// Ours
import { success, failure, boundary_error } from '../result';
import type { BrowserDatabase, ContentFileRecord, ScreenOverrideRevision } from '../storage/browser_database';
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

/**
 * The browser's single content storage API, mirroring the firmware `ContentFiles`: plain files keyed by
 * `(interface_id, path)`, no revisions, manifests or hashes (plan A9/U10). Persistent mode uses IndexedDB; the explicit
 * ephemeral mode keeps a bounded in-memory map for browsers whose storage is unavailable. Every returned buffer is a copy.
 * `generation(interface_id)` increases on every write so caches keyed by interface id can detect replaced content.
 */
export class ContentFiles {
 private mode: 'persistent' | 'ephemeral' = 'persistent'; private disposed = false;
 private memory = new Map<string, Map<string, ContentFileRecord>>(); private generations = new Map<string, number>(); private remotes = new Map<string, RemoteReader>();
 private mirrors = new Map<string, ContentMirror>();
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

 /**
  * Replace (or with undefined detach) the mirror of one interface. It is called for screen edits and their undo, not for
  * imports or per-parameter overrides (which exist only in this browser). It reports its own failures.
  */
 attach_mirror(interface_id: string, mirror: ContentMirror | undefined): void {
  if (mirror) this.mirrors.set(interface_id, mirror); else this.mirrors.delete(interface_id);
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
   } else {
    const { content_files, screen_edit_undo, screen_overrides } = this.database;
    const replaced = await this.database.transaction('rw', [content_files, screen_edit_undo, screen_overrides], async () => {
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
     return success(undefined);
    });
    if (!replaced.ok) return replaced;
   }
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
   snapshots.set(key.value, file.bytes.slice());
  }
  const bytes = request.candidate.slice();
  const scope = request.override && { ...request.override, identity: { ...request.override.identity } };
  try {
   const edit_id = crypto.randomUUID();
   const { content_files, screen_edit_undo, screen_overrides } = this.database;
   const result = await this.database.transaction('rw', [content_files, screen_edit_undo, screen_overrides], async () => {
    const files = await content_files.where('interface_id').equals(interface_id).toArray();
    const by_path = new Map(files.map(file => [file.path, file]));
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
    by_path.set(path.value, record);
    const checked = this.check_folder([...by_path.values()]); if (!checked.ok) return checked;
    await content_files.put(record);
    await screen_edit_undo.put({ interface_id, path: path.value, edit_id, prior });
    return success(edit_id);
   });
   if (result.ok) { this.bump(interface_id); if (!scope) await this.mirrors.get(interface_id)?.(path.value, bytes.slice()); }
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
   if (result.ok) this.bump(interface_id);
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
   const { content_files, screen_edit_undo } = this.database;
   let restored: Uint8Array | undefined;
   const result = await this.database.transaction('rw', [content_files, screen_edit_undo], async () => {
    const undo = await screen_edit_undo.get(key);
    const files = await content_files.where('interface_id').equals(interface_id).toArray();
    const current = files.find(file => file.path === path.value);
    if (!undo || undo.edit_id !== edit_id || current?.edit_id !== edit_id) return failure('edit_conflict', 'This edit is no longer the current saved screen.');
    const checked = this.check_folder(files.filter(file => file !== current).concat(undo.prior)); if (!checked.ok) return checked;
    await content_files.put(undo.prior);
    restored = undo.prior.bytes;
    await screen_edit_undo.delete(key);
    return success(undefined);
   });
   if (result.ok) { this.bump(interface_id); if (restored) await this.mirrors.get(interface_id)?.(path.value, restored.slice()); }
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
   } else await this.database.transaction('rw', [this.database.content_files, this.database.screen_edit_undo], async () => {
    const { content_files, screen_edit_undo } = this.database;
    const prior = await content_files.get([interface_id, key.value]);
    outcome = apply(prior);
    if (prior && outcome.ok && outcome.value.record) {
     const edit_id = crypto.randomUUID();
     await content_files.put({ ...outcome.value.record, edit_id });
     await screen_edit_undo.put({ interface_id, path: key.value, edit_id, prior });
    }
   });
   if (!outcome.ok) return outcome;
   const changed = outcome.value.record !== undefined;
   if (changed) { this.bump(interface_id); await this.mirrors.get(interface_id)?.(key.value, outcome.value.bytes.slice()); }
   return success({ bytes: outcome.value.bytes, changed });
  } catch (error) { return { ok: false, error: boundary_error(error, 'Update interface content file') }; }
 }

 dispose(): void { this.disposed = true; this.memory.clear(); this.remotes.clear(); this.mirrors.clear(); }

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
  if (!remote) {
   const message = path.startsWith('shared/')
    ? `Shared file ${path} is missing. Import the package with its shared folder, or select the bundled interface.`
    : `Content file ${path} is not stored for this interface.`;
   return failure('content_missing', message, false);
  }
  const fetched = await remote(path, max_bytes, signal ?? new AbortController().signal); if (!fetched.ok) return fetched;
  // Read-through caching is best effort: a failed store still returns the fetched bytes.
  await this.write(interface_id, path, fetched.value);
  return success(fetched.value.slice());
 }
}

/** Compare source snapshots without asynchronous work inside the storage transaction. */
function same_bytes(left: Uint8Array, right: Uint8Array): boolean {
 return left.length === right.length && left.every((byte, index) => byte === right[index]);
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
