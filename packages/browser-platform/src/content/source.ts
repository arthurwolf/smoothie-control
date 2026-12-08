import type { Result } from '@smoothie-control/contracts';
import { failure, success, boundary_error } from '../result';
import type { DirectoryHandle } from './directory_source';
/**
 * The source enumerates names without loading bytes; reads own copied buffers. `inventory: 'complete'` lists every file;
 * `'partial'` (an HTTP directory) lists only package.yaml, so other files are read on demand. `interface_id` is set when
 * the source is an interface folder with a known identity (an SD folder: `sd:<folder>`).
 */
export interface PackageSource { readonly label: string; readonly inventory:'complete'|'partial'; readonly interface_id?: string; /** The granted SD root this interface came from; edits are saved back to it. */ readonly card?: DirectoryHandle; paths(signal: AbortSignal): Promise<Result<readonly string[]>>; read(path: string, max_bytes: number, signal: AbortSignal): Promise<Result<Uint8Array>>; dispose(): void; }
export interface PackageReadLimits { max_files: number; max_file_bytes: number; max_package_bytes: number; max_decoded_pixels: number; }
export const DEFAULT_PACKAGE_LIMITS: PackageReadLimits = { max_files: 4096, max_file_bytes: 16 * 1024 * 1024, max_package_bytes: 64 * 1024 * 1024, max_decoded_pixels: 16 * 1024 * 1024 };
/** Stream reads stop at the limit rather than allocating an unbounded response. */
export async function bounded_stream(stream: ReadableStream<Uint8Array> | null, max_bytes: number, signal: AbortSignal): Promise<Result<Uint8Array>> {
 if (!Number.isSafeInteger(max_bytes) || max_bytes < 0) return failure('invalid_limit', 'Invalid byte limit.', false);
 if (!stream) return success(new Uint8Array());
 const reader = stream.getReader(); const chunks: Uint8Array[] = []; let total = 0;
 const cancel = (): void => { void reader.cancel().catch(() => undefined); };
 signal.addEventListener('abort', cancel, { once: true });
 try {
  while (true) {
   if (signal.aborted) return failure('cancelled', 'Package read cancelled.');
   const next = await reader.read(); if (next.done) break;
   total += next.value.byteLength;
   if (total > max_bytes) { await reader.cancel(); return failure('byte_limit', 'Package file exceeds the configured byte limit.', false); }
   if(next.value.byteLength){if(chunks.length>=65536){await reader.cancel();return failure('chunk_limit','Package stream contains too many fragments.',false);}chunks.push(next.value.slice());}
  }
  if(signal.aborted)return failure('cancelled','Package read cancelled.');
  const bytes = new Uint8Array(total); let offset = 0;
  for (const chunk of chunks) { bytes.set(chunk, offset); offset += chunk.byteLength; }
  return success(bytes);
 } catch (error) { return { ok: false, error: boundary_error(error, 'Read package bytes') }; }
 finally { signal.removeEventListener('abort', cancel); reader.releaseLock(); }
}
