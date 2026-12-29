// External
import type { Result } from '@smoothie-control/contracts';
// Ours
import type { BrowserDatabase, ContentFileRecord, ContentTotals } from './browser_database';
import type { PackageReadLimits } from '../content/source';
import { failure, success } from '../result';

/** Build a missing summary once for a previously installed interface. Walk
 * records individually so old installations need no bulk migration at startup. */
async function totals_for(database: BrowserDatabase, interface_id: string): Promise<ContentTotals> {
    const current = await database.content_totals.get(interface_id);
    if (current) return current;
    const totals = { interface_id, files: 0, bytes: 0 };
    await database.content_files.where('interface_id').equals(interface_id).each(record => {
        ++totals.files;
        totals.bytes += record.bytes.byteLength;
    });
    return totals;
}

/** Index only the last interface being filled. The transaction always reads
 * its totals first. A different writer, a replacement or a rolled back insert
 * cannot reuse the same names_id, even when both sets have the same size. */
export class ContentNameIndex {
    private last?: { interface_id: string; names_id: string; names: Set<string> };

    /** A miss loads keys only. Never fetch the file bodies to check aliases. */
    async names(database: BrowserDatabase, totals: ContentTotals): Promise<Set<string>> {
        const { interface_id, names_id } = totals;
        if (names_id && this.last?.interface_id === interface_id &&
            this.last.names_id === names_id && this.last.names.size === totals.files) {
            return this.last.names;
        }
        const keys = await database.content_files.where('interface_id').equals(interface_id).primaryKeys();
        const names = new Set<string>();
        for (const [, path] of keys) names.add(path.toLowerCase());
        return names;
    }

    /** Publish only after the new summary has been accepted by the transaction. */
    remember(totals: ContentTotals, names: Set<string>): void {
        const { interface_id, names_id } = totals;
        this.last = names_id ? { interface_id, names_id, names } : undefined;
    }

    /** Release the working set when storage closes or switches mode. */
    clear(): void { this.last = undefined; }
}

interface Replacement {
    readonly index?: ContentNameIndex;
    readonly prior: ContentFileRecord | undefined;
    readonly record: ContentFileRecord;
    readonly limits: PackageReadLimits;
    readonly retired?: (() => boolean) | undefined;
}

/** Must run in the same read/write transaction as the lookup of prior and
 * the undo change. An aborted transaction restores the counts with the file. */
export async function store_content_file(database: BrowserDatabase, change: Replacement): Promise<Result<void>> {
    const { record, prior, limits } = change;
    const { interface_id, path } = record;
    const previous = await totals_for(database, interface_id);
    const files = previous.files + (prior ? 0 : 1);
    const bytes = previous.bytes - (prior?.bytes.byteLength ?? 0) + record.bytes.byteLength;
    if (files > limits.max_files) return failure('file_limit', 'Interface has more files than the host limit.', false);
    if (bytes > limits.max_package_bytes || record.bytes.byteLength > limits.max_file_bytes) {
        return failure('byte_limit', 'Interface exceeds the host byte limit.', false);
    }
    if (!Number.isSafeInteger(bytes) || bytes < record.bytes.byteLength || !Number.isSafeInteger(files) || files < 1 ||
        (prior && (prior.path !== path || prior.interface_id !== interface_id))) {
        return failure('content_invalid', 'Stored interface totals or file identity are inconsistent.', false);
    }
    const next: ContentTotals = { interface_id, files, bytes };
    let names: Set<string> | undefined;
    if (!prior) {
        names = await (change.index ?? new ContentNameIndex()).names(database, previous);
        if (names.has(path.toLowerCase())) {
            return failure('path_collision', 'Interface paths differ only by letter case.', false);
        }
        // Untrusted HTTP origins may lack randomUUID. Keep the full key check there.
        if (change.index && typeof globalThis.crypto?.randomUUID === 'function') next.names_id = crypto.randomUUID();
    } else if (previous.names_id) next.names_id = previous.names_id;
    if (change.retired?.()) return failure('cancelled', 'Content source changed before caching.');
    await database.content_files.put(record);
    await database.content_totals.put(next);
    if (names && change.index) {
        names.add(path.toLowerCase());
        change.index.remember(next, names);
    }
    return success(undefined);
}
