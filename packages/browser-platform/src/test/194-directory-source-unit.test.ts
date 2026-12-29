// External
import { describe, expect, it } from 'bun:test';
// Ours
import { directory_source, type DirectoryHandle } from '../content/directory_source';
import { bounded_stream, DEFAULT_PACKAGE_LIMITS, type PackageSource } from '../content/source';
import { read_inventory } from '../content/read_inventory';
import { FakeCard } from './support/fake_card';

const signal = new AbortController().signal;

describe('reading an indexed folder', () => {
    it('uses the enumerated handle for each read and gets fresh bytes', async () => {
        const card = new FakeCard();
        card.add('nested/a.yaml', Uint8Array.of(7));
        const handle = card.handle();
        const root: DirectoryHandle = {
            ...handle,
            getDirectoryHandle: async () => { throw new Error('unexpected directory lookup'); },
        };
        const source = directory_source(root, { ...DEFAULT_PACKAGE_LIMITS, max_files: 1 });
        expect(await source.paths(signal)).toEqual({ ok: true, value: ['nested/a.yaml'] });
        for (const byte of [7, 42]) {
            card.add('nested/a.yaml', Uint8Array.of(byte));
            expect(await source.read('nested/a.yaml', 1, signal)).toEqual({ ok: true, value: Uint8Array.of(byte) });
        }
        expect((await source.read('nested/a.yaml', 0, signal)).ok).toBe(false);
        source.dispose();
        expect((await source.paths(signal)).ok).toBe(false);
        expect((await source.read('nested/a.yaml', 1, signal)).ok).toBe(false);
    });

    it('drops old handles if a second inventory finds a case collision', async () => {
        const card = new FakeCard();
        card.add('nested/a.yaml', Uint8Array.of(7));
        const source = directory_source(card.handle(), DEFAULT_PACKAGE_LIMITS);
        expect((await source.paths(signal)).ok).toBe(true);
        card.add('NESTED/b.yaml', Uint8Array.of(8));
        expect(await source.paths(signal)).toMatchObject({ ok: false, error: { code: 'path_collision' } });
        expect(await source.read('nested/a.yaml', 1, signal)).toMatchObject({ ok: false, error: { code: 'unindexed_path' } });
        expect(card.reads).toEqual([]);
    });

    it('does not publish an in-flight read after disposal', async () => {
        const card = new FakeCard();
        card.add('a.yaml', Uint8Array.of(7));
        const source = directory_source(card.handle(), DEFAULT_PACKAGE_LIMITS);
        expect((await source.paths(signal)).ok).toBe(true);
        const pending = source.read('a.yaml', 1, signal);
        source.dispose();
        expect(await pending).toMatchObject({ ok: false, error: { code: 'cancelled' } });
    });
});

describe('reading a file of known size', () => {
    it('accepts split input and rejects a different length in either direction', async () => {
        for (const count of [1, 2, 3]) {
            const stream = new ReadableStream<Uint8Array>({
                start(controller) {
                    for (let i = 0; i < count; ++i) controller.enqueue(Uint8Array.of(i));
                    controller.close();
                },
            });
            const file = new File(['ab'], 'example');
            Object.defineProperty(file, 'stream', { value: () => stream });
            const read = await bounded_stream(file, 8, signal);
            if (count === 2) expect(read).toEqual({ ok: true, value: Uint8Array.of(0, 1) });
            else expect(read).toMatchObject({ ok: false, error: { code: count === 1 ? 'short_read' : 'byte_limit' } });
            expect(stream.locked).toBe(false);
        }
    });
});

describe('overlapping reads during folder admission', () => {
    const paths = new Set(['a', 'package.yaml', 'b', 'c', 'd', 'e', 'f']);
    const manifest = Uint8Array.of(42);
    const limits = { ...DEFAULT_PACKAGE_LIMITS, max_file_bytes: 2, max_package_bytes: 9 };
    it.each([true, false])('keeps the original order and respects independent_reads=%s', async independent_reads => {
        let active = 0, peak = 0, reserved = 0;
        const seen: string[] = [];
        const source: PackageSource = {
            label: 'synthetic input', inventory: 'complete', independent_reads, dispose: () => undefined,
            paths: async () => ({ ok: true, value: [...paths] }),
            async read(path, max_bytes) {
                ++active;
                peak = Math.max(peak, active);
                reserved += max_bytes;
                seen.push(path);
                expect(reserved).toBeLessThanOrEqual(limits.max_package_bytes - 1);
                await Promise.resolve();
                --active;
                reserved -= max_bytes - 1;
                return { ok: true, value: Uint8Array.of(path.charCodeAt(0)) };
            },
        };
        const result = await read_inventory({ source, paths, limits, signal, manifest });
        if (!result.ok) throw new Error(result.error.message);
        expect(peak).toBe(independent_reads ? 4 : 1);
        expect(seen).toEqual(['a', 'b', 'c', 'd', 'e', 'f']);
        expect(result.value.map(item => item.path)).toEqual(['package.yaml', ...seen]);
        expect(result.value.map(item => item.bytes[0])).toEqual([42, 97, 98, 99, 100, 101, 102]);
    });

    it('does not start a later batch after failure or cancellation', async () => {
        for (const mode of ['failure', 'cancel', 'oversize']) {
            const owner = new AbortController();
            const seen: string[] = [];
            const source: PackageSource = {
                label: 'synthetic failure', inventory: 'complete', independent_reads: true, dispose: () => undefined,
                paths: async () => ({ ok: true, value: [...paths] }),
                async read(path) {
                    seen.push(path);
                    await Promise.resolve();
                    if (mode === 'cancel') owner.abort();
                    if (mode === 'failure' && path === 'b') return { ok: false, error: { code: 'missing', message: path, retryable: false } };
                    if (mode === 'failure' && path === 'd') throw new Error('later failure');
                    return { ok: true, value: new Uint8Array(mode === 'oversize' ? 3 : 1) };
                },
            };
            const result = await read_inventory({ source, paths, limits, signal: owner.signal, manifest });
            const code = mode === 'cancel' ? 'cancelled' : mode === 'failure' ? 'missing' : 'byte_limit';
            expect(result).toMatchObject({ ok: false, error: { code } });
            expect(seen).toEqual(['a', 'b', 'c', 'd']);
        }
    });
});
