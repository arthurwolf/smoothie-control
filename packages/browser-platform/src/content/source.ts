import type { Result } from '@smoothie-control/contracts';
import { failure, success, boundary_error } from '../result';
import type { DirectoryHandle } from './directory_source';
/**
 * The source enumerates names without loading bytes; reads own copied buffers. `inventory: 'complete'` lists every file;
 * `'partial'` (an HTTP directory) lists only package.yaml, so other files are read on demand. `interface_id` is set when
 * the source is an interface folder with a known identity (an SD folder: `sd:<folder>`).
 */
export interface PackageSource {
    readonly label: string;
    readonly inventory: 'complete' | 'partial';
    readonly interface_id?: string;
    /** Reads of different paths can overlap. Sequential by default. */
    readonly independent_reads?: boolean;
    /** The granted SD root this interface came from. Edits are saved back to it. */
    readonly card?: DirectoryHandle;
    paths(signal: AbortSignal): Promise<Result<readonly string[]>>;
    read(path: string, max_bytes: number, signal: AbortSignal): Promise<Result<Uint8Array>>;
    dispose(): void;
}
export interface PackageReadLimits { max_files: number; max_file_bytes: number; max_package_bytes: number; max_decoded_pixels: number; }
export const DEFAULT_PACKAGE_LIMITS: PackageReadLimits = { max_files: 4096, max_file_bytes: 16 * 1024 * 1024, max_package_bytes: 64 * 1024 * 1024, max_decoded_pixels: 16 * 1024 * 1024 };
/** A file has a known size. Copy fragments straight into its final buffer.
 * Network streams still grow only as bytes actually arrive. */
export async function bounded_stream(input: ReadableStream<Uint8Array> | File | null, max_bytes: number, signal: AbortSignal): Promise<Result<Uint8Array>> {
    if (!Number.isSafeInteger(max_bytes) || max_bytes < 0) return failure('invalid_limit', 'Invalid byte limit.', false);
    if (signal.aborted) return failure('cancelled', 'Package read cancelled.');
    if (!input) return success(new Uint8Array());
    const expected = 'getReader' in input ? undefined : input.size;
    if (expected !== undefined && (!Number.isSafeInteger(expected) || expected < 0 || expected > max_bytes)) {
        return failure('byte_limit', 'Package file exceeds the configured byte limit.', false);
    }

    try {
        const output = expected === undefined ? undefined : new Uint8Array(expected);
        const stream = 'getReader' in input ? input : input.stream();
        const reader = stream.getReader();
        const chunks: Uint8Array[] = [];
        let total = 0;
        let fragments = 0;
        const cancel = (): void => { void reader.cancel().catch(() => undefined); };
        signal.addEventListener('abort', cancel, { once: true });
        try {
            for (;;) {
                const next = await reader.read();
                if (signal.aborted) return failure('cancelled', 'Package read cancelled.');
                if (next.done) break;
                if (++fragments > 65536) {
                    cancel();
                    return failure('chunk_limit', 'Package stream contains too many fragments.', false);
                }
                const length = next.value.byteLength;
                if (length > (expected ?? max_bytes) - total) {
                    cancel();
                    return failure('byte_limit', 'Package file exceeds the configured byte limit.', false);
                }
                if (!length) continue;
                if (output) output.set(next.value, total);
                else chunks.push(new Uint8Array(next.value));
                total += length;
            }
        } finally {
            signal.removeEventListener('abort', cancel);
            reader.releaseLock();
        }
        if (output) {
            if (total !== expected) return failure('short_read', 'Package file ended before its reported size.', true);
            return success(output);
        }
        if (chunks.length === 1) return success(chunks[0]!);
        const bytes = new Uint8Array(total);
        let offset = 0;
        for (const chunk of chunks) {
            bytes.set(chunk, offset);
            offset += chunk.byteLength;
        }
        return success(bytes);
    } catch (error) {
        return { ok: false, error: boundary_error(error, 'Read package bytes') };
    }
}
