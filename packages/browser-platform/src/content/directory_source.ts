import { normalize_content_path } from '@smoothie-control/core';
import type { Result } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import { bounded_stream, type PackageSource, type PackageReadLimits } from './source';
/** Minimal injected filesystem facades avoid depending on unsupported browser globals. */
export interface DirectoryHandle { readonly kind: 'directory'; readonly name: string; entries(): AsyncIterableIterator<[string, DirectoryHandle | FileHandle]>; getDirectoryHandle(name: string): Promise<DirectoryHandle>; getFileHandle(name: string): Promise<FileHandle>; }
export interface FileHandle { readonly kind: 'file'; getFile(): Promise<File>; }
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
