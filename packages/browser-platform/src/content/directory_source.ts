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
 const slash = path.lastIndexOf('/');
 const directory = slash < 0 ? root : await find_directory(root, path.slice(0, slash));
 if (!directory) return;
 const name = path.slice(slash + 1);
 // Check the entry kind without opening its data or walking the path twice.
 try { await directory.getFileHandle(name); }
 catch (error) { if (is_missing(error)) return; throw error; }
 if (!directory.removeEntry) throw new Error('The folder was not opened for writing.');
 try { await directory.removeEntry(name); }
 catch (error) { if (!(error instanceof DOMException && error.name === 'NotFoundError')) throw error; }
}
interface DirectoryOptions extends PackageReadLimits {
    readonly include?: (path: string, is_directory: boolean) => boolean;
}

/** Retain the handles returned by enumeration for this import only. Each
 * read still obtains a fresh File, so edits or a revoked grant stay visible. */
export function directory_source(root: DirectoryHandle, limits: DirectoryOptions): PackageSource {
    let disposed = false;
    let indexed: Map<string, FileHandle> | undefined;
    let revision = 0;

    return {
        label: root.name,
        inventory: 'complete',
        independent_reads: true,
        async paths(signal) {
            if (disposed || signal.aborted) return failure('cancelled', 'Directory import cancelled.');
            const generation = ++revision;
            indexed = undefined;
            const files = new Map<string, FileHandle>();
            const folded = new Set<string>();
            const pending = [{ handle: root, prefix: '', depth: 0 }];
            try {
                for (const current of pending) {
                    if (current.depth > 32) return failure('depth_limit', 'Package directory is too deep.', false);
                    for await (const [name, handle] of current.handle.entries()) {
                        if (disposed || generation !== revision || signal.aborted) return failure('cancelled', 'Directory import cancelled.');
                        if (name.includes('/') || name.includes('\\')) return failure('invalid_path', 'Invalid directory entry.', false);
                        const path = normalize_content_path(current.prefix + name);
                        if (!path.ok) return path;
                        const key = path.value.toLowerCase();
                        if (folded.has(key)) return failure('path_collision', 'Directory has duplicate or case-colliding package paths.', false);
                        folded.add(key);
                        if (folded.size > 2 * limits.max_files) return failure('file_limit', 'Package directory has too many entries.', false);
                        if (limits.include && !limits.include(path.value, handle.kind === 'directory')) continue;
                        if (handle.kind === 'directory') {
                            if (pending.length > limits.max_files) return failure('file_limit', 'Package has too many directories.', false);
                            pending.push({ handle, prefix: path.value + '/', depth: current.depth + 1 });
                        } else {
                            if (current.depth >= 32) return failure('depth_limit', 'Package path exceeds directory depth limit.', false);
                            if (files.size >= limits.max_files) return failure('file_limit', 'Package directory has too many files.', false);
                            files.set(path.value, handle);
                        }
                    }
                }
                if (disposed || generation !== revision || signal.aborted) return failure('cancelled', 'Directory import cancelled.');
                indexed = files;
                return success([...files.keys()]);
            } catch (error) {
                return { ok: false, error: boundary_error(error, 'Inspect package directory') };
            }
        },
        async read(path, max_bytes, signal) {
            if (disposed || signal.aborted) return failure('cancelled', 'Directory source closed.');
            const generation = revision;
            let handle = indexed?.get(path);
            if (!handle) {
                const normalized = normalize_content_path(path);
                if (!normalized.ok) return normalized;
                handle = indexed?.get(normalized.value);
                if (!handle) return failure('unindexed_path', 'Enumerate the package directory before reading a listed file.', false);
            }
            try {
                const file = await handle.getFile();
                if (generation !== revision) return failure('cancelled', 'Directory source changed.');
                const result = await bounded_stream(file, Math.min(max_bytes, limits.max_file_bytes), signal);
                if (generation !== revision) return failure('cancelled', 'Directory source changed.');
                return result;
            } catch (error) {
                return { ok: false, error: boundary_error(error, 'Read directory file') };
            }
        },
        dispose() {
            disposed = true;
            ++revision;
            indexed = undefined;
        },
    };
}
