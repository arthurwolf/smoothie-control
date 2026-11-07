import { normalize_content_path } from '@smoothie-control/core';
import type { Result } from '@smoothie-control/contracts';
import { success, failure } from '../result';
import { bounded_stream, type PackageSource, type PackageReadLimits } from './source';
/** A picked directory may have one common outer folder; callers declare that root. */
export function file_list_source(files: readonly File[], limits: PackageReadLimits, root_prefix = ''): Result<PackageSource> {
 if (files.length > limits.max_files) return failure('file_limit', 'Too many selected files.', false);
 const entries = new Map<string, File>(); const folded = new Set<string>(); let total = 0;
 for (const file of files) {
  const supplied = file.webkitRelativePath || file.name;
  if (root_prefix && !supplied.startsWith(root_prefix)) return failure('package_root', 'Selected files do not share the chosen root.', false);
  const path = normalize_content_path(supplied.slice(root_prefix.length)); if (!path.ok) return path;
  const collision = path.value.toLocaleLowerCase('en-US');
  if (entries.has(path.value) || folded.has(collision)) return failure('path_collision', 'Duplicate or case-colliding package path.', false);
  total += file.size;
  if (file.size > limits.max_file_bytes || total > limits.max_package_bytes) return failure('byte_limit', 'Selected package exceeds host limits.', false);
  entries.set(path.value, file); folded.add(collision);
 }
 let disposed = false;
 return success({ label: 'Picked files', inventory:'complete', async paths(signal) { return disposed || signal.aborted ? failure('cancelled', 'Package source closed.') : success([...entries.keys()]); },
  async read(path, max_bytes, signal) {
   if (disposed || signal.aborted) return failure('cancelled', 'Package source closed.');
   const normalized = normalize_content_path(path); if (!normalized.ok) return normalized;
   const file = entries.get(normalized.value); if (!file) return failure('missing_file', 'Selected package does not contain this path.', false);
   if (file.size > max_bytes) return failure('byte_limit', `Package file ${normalized.value} (${file.size} bytes) exceeds the requested limit (${max_bytes} bytes).`, false);
   return bounded_stream(file.stream(), max_bytes, signal);
  }, dispose() { disposed = true; entries.clear(); }
 });
}
