import { normalize_content_path } from '@smoothie-control/core';
import type { Result } from '@smoothie-control/contracts';
import { success, failure } from '../result';
import { bounded_stream, type PackageSource, type PackageReadLimits } from './source';
/** Built-in downloads transfer their byte buffers to the source. Callers must not reuse them. */
export interface DownloadedFile { readonly name: string; readonly content: ArrayBuffer; }
type PackageFile = File | DownloadedFile;

/** Size of the selected file or the original response body. */
function file_size(file: PackageFile): number {
 return 'content' in file ? file.content.byteLength : file.size;
}

/** A picked directory may have one common outer folder; callers declare that root. */
export function file_list_source(files: readonly PackageFile[], limits: PackageReadLimits, root_prefix = ''): Result<PackageSource> {
 if (files.length > limits.max_files) return failure('file_limit', 'Too many selected files.', false);
 const entries = new Map<string, PackageFile>(); const folded = new Set<string>(); let total = 0;
 for (const file of files) {
  const supplied = 'content' in file ? file.name : file.webkitRelativePath || file.name;
  if (root_prefix && !supplied.startsWith(root_prefix)) return failure('package_root', 'Selected files do not share the chosen root.', false);
  const path = normalize_content_path(supplied.slice(root_prefix.length)); if (!path.ok) return path;
  const collision = path.value.toLocaleLowerCase('en-US');
  if (entries.has(path.value) || folded.has(collision)) return failure('path_collision', 'Duplicate or case-colliding package path.', false);
  const size = file_size(file);
  total += size;
  if (size > limits.max_file_bytes || total > limits.max_package_bytes) return failure('byte_limit', 'Selected package exceeds host limits.', false);
  entries.set(path.value, file); folded.add(collision);
 }
 let disposed = false;
 return success({ label: 'Picked files', inventory:'complete', independent_reads: true, async paths(signal) { return disposed || signal.aborted ? failure('cancelled', 'Package source closed.') : success([...entries.keys()]); },
  async read(path, max_bytes, signal) {
   if (disposed || signal.aborted) return failure('cancelled', 'Package source closed.');
   // Exact keys already passed the engine path check when the list was built.
   let file = entries.get(path);
   if (!file) {
    const normalized = normalize_content_path(path); if (!normalized.ok) return normalized;
    path = normalized.value;
    file = entries.get(path);
    if (!file) return failure('missing_file', 'Selected package does not contain this path.', false);
   }
   const size = file_size(file);
   if (size > max_bytes) return failure('byte_limit', `Package file ${path} (${size} bytes) exceeds the requested limit (${max_bytes} bytes).`, false);
   if ('content' in file) {
    if (!Number.isSafeInteger(max_bytes) || max_bytes < 0) return failure('invalid_limit', 'Invalid byte limit.', false);
    return success(new Uint8Array(file.content.slice(0)));
   }
   return bounded_stream(file, max_bytes, signal);
  }, dispose() { disposed = true; entries.clear(); }
 });
}
