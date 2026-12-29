// External
import type { Result } from '@smoothie-control/contracts';
// Ours
import type { ContentFileWrite } from './content_files';
import type { PackageReadLimits, PackageSource } from './source';
import { boundary_error, failure, success } from '../result';

interface InventoryRead {
    readonly source: PackageSource;
    readonly paths: ReadonlySet<string>;
    readonly manifest: Uint8Array;
    readonly limits: PackageReadLimits;
    readonly signal: AbortSignal;
}

/** Prepare an import before its transaction. Only sources with independent
 * file handles can opt into parallel reads. Reserve the worst-case bytes for
 * each read, and leave the manifest first regardless of directory order. */
export async function read_inventory(input: InventoryRead): Promise<Result<ContentFileWrite[]>> {
    const { source, paths, manifest, limits, signal } = input;
    const files: ContentFileWrite[] = [{ path: 'package.yaml', bytes: manifest }];
    if (!Number.isSafeInteger(limits.max_file_bytes) || limits.max_file_bytes < 0 ||
        !Number.isSafeInteger(limits.max_package_bytes) || limits.max_package_bytes < 0) {
        return failure('invalid_limit', 'Invalid interface read limits.', false);
    }
    let remaining = limits.max_package_bytes - manifest.byteLength;
    if (remaining < 0 || manifest.byteLength > limits.max_file_bytes) {
        return failure('byte_limit', 'Selected interface exceeds the host byte limit.', false);
    }
    const names = paths.values();
    const maximum = source.independent_reads ? 4 : 1;
    while (!signal.aborted) {
        const bound = Math.min(remaining, limits.max_file_bytes);
        const parallel = bound > 0 ? Math.min(maximum, Math.floor(remaining / bound)) : 1;
        const batch: string[] = [];
        while (batch.length < parallel) {
            const next = names.next();
            if (next.done) break;
            if (next.value !== 'package.yaml') batch.push(next.value);
        }
        if (!batch.length) return success(files);
        // Keep the first failure in listing order, even when later files are
        // faster. An error never starts another batch or exposes a partial set.
        const responses = await Promise.all(batch.map(async path => {
            try { return await source.read(path, bound, signal); }
            catch (error) { return { ok: false as const, error: boundary_error(error, 'Read interface member') }; }
        }));
        if (signal.aborted) break;
        for (const [index, response] of responses.entries()) {
            if (!response.ok) return response;
            if (response.value.byteLength > bound) {
                return failure('byte_limit', 'Selected interface exceeds the host byte limit.', false);
            }
            remaining -= response.value.byteLength;
            files.push({ path: batch[index]!, bytes: response.value });
        }
    }
    return failure('cancelled', 'Interface import retired.');
}
