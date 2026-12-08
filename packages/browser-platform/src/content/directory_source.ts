import { normalize_content_path } from '@smoothie-control/core';
import type { Result } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import { bounded_stream, type PackageSource, type PackageReadLimits } from './source';
/** Minimal injected filesystem facades avoid depending on unsupported browser globals. */
export interface DirectoryHandle { readonly kind: 'directory'; readonly name: string; entries(): AsyncIterableIterator<[string, DirectoryHandle | FileHandle]>; getDirectoryHandle(name: string, options?: { create?: boolean }): Promise<DirectoryHandle>; getFileHandle(name: string, options?: { create?: boolean }): Promise<FileHandle>; /** Present on writable grants. */ removeEntry?(name: string): Promise<void>; }
export interface FileHandle { readonly kind: 'file'; getFile(): Promise<File>; /** Present on writable grants. */ createWritable?(): Promise<WritableFile>; }
/** The browser publishes the written bytes atomically on close; abort discards them. */
export interface WritableFile { write(bytes: Uint8Array<ArrayBuffer>): Promise<void>; close(): Promise<void>; abort(): Promise<void>; }

const is_missing = (error: unknown): boolean => error instanceof DOMException && (error.name === 'NotFoundError' || error.name === 'TypeMismatchError');
/** The directory at a `/`-separated path below `root`, or undefined when it does not exist. */
export async function find_directory(root: DirectoryHandle, path: string): Promise<DirectoryHandle | undefined> {
 try { let directory = root; for (const part of path.split('/')) directory = await directory.getDirectoryHandle(part); return directory; }
 catch (error) { if (is_missing(error)) return undefined; throw error; }
}
/** A file below `root`, or undefined when it does not exist. */
export async function read_file(root: DirectoryHandle, path: string): Promise<File | undefined> {
 const slash = path.lastIndexOf('/');
 const directory = slash < 0 ? root : await find_directory(root, path.slice(0, slash));
 if (!directory) return undefined;
 try { return await (await directory.getFileHandle(path.slice(slash + 1))).getFile(); }
 catch (error) { if (is_missing(error)) return undefined; throw error; }
}
/** Create or replace one file of a read-write grant. Throws when the grant or the card refuses. */
export async function write_file(root: DirectoryHandle, path: string, bytes: Uint8Array, options: { create_directories?: boolean } = {}): Promise<void> {
 const parts = path.split('/'); const name = parts.pop()!; let directory = root;
 for (const part of parts) directory = await directory.getDirectoryHandle(part, { create: options.create_directories === true });
 const file = await directory.getFileHandle(name, { create: true });
 if (!file.createWritable) throw new Error('The folder was not opened for writing.');
 const writable = await file.createWritable();
 try { await writable.write(Uint8Array.from(bytes)); await writable.close(); }
 catch (error) { await writable.abort().catch(() => undefined); throw error; }
}
/** Remove one file if it exists. */
export async function remove_file(root: DirectoryHandle, path: string): Promise<void> {
 if (!await read_file(root, path)) return;
 const slash = path.lastIndexOf('/');
 const directory = slash < 0 ? root : await find_directory(root, path.slice(0, slash));
 if (!directory?.removeEntry) throw new Error('The folder was not opened for writing.');
 await directory.removeEntry(path.slice(slash + 1));
}
/** Walk only descendants of an explicitly granted directory, with bounded depth/count. */
export function directory_source(root: DirectoryHandle, limits: PackageReadLimits): PackageSource {
 let disposed = false;let indexed:Set<string>|undefined;
 return { label: root.name,inventory:'complete', async paths(signal) {
  const paths: string[] = []; const pending: { handle: DirectoryHandle; prefix: string; depth: number }[] = [{ handle: root, prefix: '', depth: 0 }];
  try {
   while (pending.length) {
    const current = pending.shift(); if (!current) break;
    if (current.depth > 32) return failure('depth_limit', 'Package directory is too deep.', false);
    for await (const [name, handle] of current.handle.entries()) {
     if (disposed || signal.aborted) return failure('cancelled', 'Directory import cancelled.');
     const path = normalize_content_path(current.prefix + name); if (!path.ok) return path;
     if (handle.kind === 'directory') pending.push({ handle, prefix: path.value + '/', depth: current.depth + 1 }); else paths.push(path.value);
     if (paths.length + pending.length > limits.max_files) return failure('file_limit', 'Package directory has too many entries.', false);
    }
   }
   const folded=new Set<string>();for(const path of paths){const key=path.toLocaleLowerCase('en-US');if(folded.has(key))return failure('path_collision','Directory has duplicate or case-colliding package paths.',false);folded.add(key);}indexed=new Set(paths);return success(paths);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Inspect package directory') }; }
 }, async read(path, max_bytes, signal) {
  const normalized = normalize_content_path(path); if (!normalized.ok) return normalized;
  if (disposed || signal.aborted) return failure('cancelled', 'Directory source closed.');
  if(!indexed?.has(normalized.value))return failure('unindexed_path','Enumerate the granted package directory before reading a listed file.',false);
  try {
   const parts = normalized.value.split('/'); if(parts.length>32)return failure('depth_limit','Package path exceeds directory depth limit.',false); const filename = parts.pop(); if (!filename) return failure('invalid_path', 'Missing filename.', false);
   let directory = root; for (const part of parts) directory = await directory.getDirectoryHandle(part);
   const file = await (await directory.getFileHandle(filename)).getFile();
   if (file.size > Math.min(max_bytes, limits.max_file_bytes)) return failure('byte_limit', 'Package file is too large.', false);
   return bounded_stream(file.stream(), max_bytes, signal);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Read directory file') }; }
 }, dispose() { disposed = true;indexed?.clear();indexed=undefined; } };
}
