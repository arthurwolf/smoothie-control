// External
import { indexedDB, IDBKeyRange } from 'fake-indexeddb';
import Dexie from 'dexie';
import { afterEach, describe, expect, it } from 'bun:test';
import type { Result } from '@smoothie-control/contracts';
// Ours
import { BrowserDatabase } from '../storage/browser_database';
import { DiagnosticRepository } from '../storage/diagnostic_repository';
import { ContentFiles } from '../content/content_files';
import { DEFAULT_PACKAGE_LIMITS } from '../content/source';
import { SettingsRepository } from '../storage/settings_repository';

const original_dependencies = { ...Dexie.dependencies };
const databases: BrowserDatabase[] = [];
function unwrap<T>(result: Result<T>): T { if (!result.ok) throw new Error(`${result.error.code}: ${result.error.message}`); return result.value; }
function storage(): { database: BrowserDatabase; files: ContentFiles } {
 Dexie.dependencies.indexedDB = indexedDB; Dexie.dependencies.IDBKeyRange = IDBKeyRange;
 const database = new BrowserDatabase(`test-browser-${crypto.randomUUID()}`, () => undefined); databases.push(database);
 return { database, files: new ContentFiles(database, DEFAULT_PACKAGE_LIMITS) };
}
// Synthetic byte inventory tests storage only; it is not authored product content.
const bytes = (...values: number[]): Uint8Array => new Uint8Array(values);
afterEach(async () => { for (const database of databases.splice(0)) { database.close(); await database.delete(); } Object.assign(Dexie.dependencies, original_dependencies); });

describe('plain content files', () => {
 it.each(['persistent', 'ephemeral'])('should isolate bounded asset pages in %s mode', async mode => {
  const { files } = storage();
  if (mode === 'ephemeral') files.use_ephemeral();
  let reads = 0;
  files.attach_remote('sd:cnc', async () => {
   reads++;
   return { ok: true, value: bytes(1, 2, 3, 4) };
  });
  const page = unwrap(await files.read_slice('sd:cnc', 'asset.bin', 1, 2));
  expect([...page]).toEqual([2, 3]);
  expect(page.buffer.byteLength).toBe(2);
  page.fill(99);
  expect([...unwrap(await files.read_slice('sd:cnc', 'asset.bin', 1, 8))]).toEqual([2, 3, 4]);
  expect(unwrap(await files.read_slice('sd:cnc', 'asset.bin', 4, 8)).length).toBe(0);
  expect((await files.read_slice('sd:cnc', 'asset.bin', 5, 1)).ok).toBe(false);
  expect((await files.read('sd:cnc', 'asset.bin', 2)).ok).toBe(false);
  expect(reads).toBe(1);
 });
 it('should store files by interface id and path and keep them after reopening', async () => {
  const { database, files } = storage();
  unwrap(await files.replace_interface('sd:cnc', [{ path: 'package.yaml', bytes: bytes(1) }, { path: 'screens/home.yaml', bytes: bytes(2, 3) }]));
  unwrap(await files.replace_interface('sd:laser', [{ path: 'package.yaml', bytes: bytes(9) }]));
  database.close(); await database.open();
  expect(unwrap(await files.paths('sd:cnc'))).toEqual(['package.yaml', 'screens/home.yaml']);
  expect([...unwrap(await files.read('sd:cnc', 'screens/home.yaml', 10))]).toEqual([2, 3]);
  expect([...unwrap(await files.read('sd:laser', 'package.yaml', 10))]).toEqual([9]);
  expect([...unwrap(await files.read_slice('sd:cnc', 'screens/home.yaml', 1, 5))]).toEqual([3]);
  expect((await files.read('sd:cnc', 'missing.yaml', 10)).ok).toBe(false);
 });
 it('should replace an interface atomically and leave other interfaces untouched', async () => {
  const { files } = storage();
  unwrap(await files.replace_interface('sd:cnc', [{ path: 'old.yaml', bytes: bytes(1) }]));
  unwrap(await files.replace_interface('sd:laser', [{ path: 'keep.yaml', bytes: bytes(2) }]));
  const before = files.generation('sd:cnc');
  unwrap(await files.replace_interface('sd:cnc', [{ path: 'new.yaml', bytes: bytes(3) }]));
  expect(unwrap(await files.paths('sd:cnc'))).toEqual(['new.yaml']);
  expect(unwrap(await files.paths('sd:laser'))).toEqual(['keep.yaml']);
  expect(files.generation('sd:cnc')).toBe(before + 1);
  // A rejected replacement (case collision) changes nothing.
  expect((await files.replace_interface('sd:cnc', [{ path: 'a.yaml', bytes: bytes(1) }, { path: 'A.yaml', bytes: bytes(2) }])).ok).toBe(false);
  expect(unwrap(await files.paths('sd:cnc'))).toEqual(['new.yaml']);
 });
 it('should copy buffers and reject invalid ids, paths and case-colliding writes', async () => {
  const { files } = storage();
  unwrap(await files.write('browser:demo', 'test.bin', bytes(1, 2, 3)));
  const read = unwrap(await files.read('browser:demo', 'test.bin', 3)); read[0] = 99;
  expect([...unwrap(await files.read('browser:demo', 'test.bin', 3))]).toEqual([1, 2, 3]);
  expect((await files.read('browser:demo', 'test.bin', 2)).ok).toBe(false);
  expect((await files.write('browser:demo', 'TEST.bin', bytes(1))).ok).toBe(false);
  expect((await files.write('usb:demo', 'test.bin', bytes(1))).ok).toBe(false);
  expect((await files.write('browser:demo', '../escape.bin', bytes(1))).ok).toBe(false);
  unwrap(await files.write('browser:demo', 'test.bin', bytes(4)));
  expect([...unwrap(await files.read('browser:demo', 'test.bin', 3))]).toEqual([4]);
  files.dispose(); expect((await files.read('browser:demo', 'test.bin', 3)).ok).toBe(false);
 });
 it('should keep explicit temporary storage in memory, bounded and isolated from IndexedDB', async () => {
  const { database, files } = storage(); files.use_ephemeral();
  expect(files.storage_mode).toBe('ephemeral');
  unwrap(await files.replace_interface('browser:temp', [{ path: 'home.yaml', bytes: bytes(5) }]));
  expect([...unwrap(await files.read('browser:temp', 'home.yaml', 1))]).toEqual([5]);
  expect(await database.content_files.count()).toBe(0);
  const huge = new Uint8Array(DEFAULT_PACKAGE_LIMITS.max_file_bytes);
  const many = Array.from({ length: Math.ceil(DEFAULT_PACKAGE_LIMITS.max_package_bytes / huge.byteLength) + 1 }, (_, index) => ({ path: `f${index}.bin`, bytes: huge }));
  expect((await files.replace_interface('browser:temp2', many)).ok).toBe(false);
 });
 it('should read through an attached remote reader once and store the result', async () => {
  const { files } = storage(); let calls = 0;
  const detach = files.attach_remote('browser:http', async () => { calls++; return { ok: true, value: bytes(7) }; });
  expect([...unwrap(await files.read('browser:http', 'home.yaml', 10))]).toEqual([7]);
  expect([...unwrap(await files.read('browser:http', 'home.yaml', 10))]).toEqual([7]);
  expect(calls).toBe(1); detach();
  expect((await files.read('browser:http', 'other.yaml', 10)).ok).toBe(false);
 });
 it('should validate persisted settings after reopening and keep the selected interface id', async () => {
  const { database } = storage(); const settings = new SettingsRepository(database);
  unwrap(await settings.write({ theme: 'blueprint-dark', density: 1.5, sound: false, volume: 0.7, selected_interface_id: 'sd:cnc' }));
  database.close(); await database.open();
  const read = unwrap(await settings.read()); expect(read.theme).toBe('blueprint-dark'); expect(read.selected_interface_id).toBe('sd:cnc');
  await database.settings.put({ key: 'appearance.v1', version: 1, value: '{"theme":"light","density":null,"sound":true,"volume":1}' });
  expect((await settings.read()).ok).toBe(false);
 });
});

describe('interface size accounting', () => {
    it.each(['persistent', 'ephemeral'])('bounds a single edit by the whole interface size in %s mode', async mode => {
        const { database } = storage();
        const files = new ContentFiles(database, { ...DEFAULT_PACKAGE_LIMITS, max_package_bytes: 4 });
        if (mode === 'ephemeral') files.use_ephemeral();
        unwrap(await files.replace_interface('sd:cnc', [
            { path: 'home.yaml', bytes: bytes(1) },
            { path: 'image.png', bytes: bytes(2, 3) },
        ]));
        unwrap(await files.update('sd:cnc', 'home.yaml', () => ({ ok: true, value: bytes(4, 5) })));
        const generation = files.generation('sd:cnc');
        expect((await files.update('sd:cnc', 'home.yaml', () => ({ ok: true, value: bytes(6, 7, 8) }))).ok).toBe(false);
        expect(files.generation('sd:cnc')).toBe(generation);
        expect(unwrap(await files.read('sd:cnc', 'home.yaml', 4))).toEqual(bytes(4, 5));
        if (mode === 'persistent') expect(await database.content_totals.get('sd:cnc')).toMatchObject({ files: 2, bytes: 4 });
    });

    it('serializes competing writes against the same budget', async () => {
        const { database } = storage();
        const limits = { ...DEFAULT_PACKAGE_LIMITS, max_package_bytes: 3 };
        const writers = [new ContentFiles(database, limits), new ContentFiles(database, limits)];
        const writes = await Promise.all(writers.map((files, index) => files.write('sd:cnc', `page-${index}.yaml`, bytes(1, 2))));
        expect(writes.filter(write => write.ok)).toHaveLength(1);
        expect(await database.content_files.count()).toBe(1);
        expect(await database.content_totals.get('sd:cnc')).toMatchObject({ files: 1, bytes: 2 });
    });

    it.each(['persistent', 'ephemeral'])('refreshes case checks for a replacement with the same byte and file counts in %s mode', async mode => {
        const { database, files } = storage();
        if (mode === 'ephemeral') files.use_ephemeral();
        unwrap(await files.write('sd:cnc', 'old.yaml', bytes(1)));
        unwrap(await files.write('sd:cnc', 'two.yaml', bytes(2)));
        const writer = mode === 'persistent' ? new ContentFiles(database, DEFAULT_PACKAGE_LIMITS) : files;
        unwrap(await writer.replace_interface('sd:cnc', [
            { path: 'new.yaml', bytes: bytes(3) }, { path: 'two.yaml', bytes: bytes(4) },
        ]));
        expect(await files.write('sd:cnc', 'NEW.yaml', bytes(5))).toMatchObject({ ok: false, error: { code: 'path_collision' } });
        unwrap(await files.write('sd:cnc', 'OLD.yaml', bytes(6)));
        expect(unwrap(await files.read('sd:cnc', 'new.yaml', 1))).toEqual(bytes(3));
    });

    it('keeps the name cache coherent across competing inserts and failed transactions', async () => {
        const { database, files } = storage();
        const peer = new ContentFiles(database, DEFAULT_PACKAGE_LIMITS);
        unwrap(await files.write('sd:cnc', 'old.yaml', bytes(1)));
        const put = database.content_totals.put;
        try {
            database.content_totals.put = () => { throw new Error('injected quota failure'); };
            expect((await files.write('sd:cnc', 'extra.yaml', bytes(2))).ok).toBe(false);
        } finally {
            database.content_totals.put = put;
        }
        unwrap(await peer.write('sd:cnc', 'plan.yaml', bytes(3)));
        unwrap(await files.write('sd:cnc', 'EXTRA.yaml', bytes(4)));
        expect(await files.write('sd:cnc', 'Plan.yaml', bytes(5))).toMatchObject({ ok: false, error: { code: 'path_collision' } });
        expect(await database.content_files.count()).toBe(3);
    });

    it('rolls back file changes when updating the byte totals fails', async () => {
        const { database, files } = storage();
        unwrap(await files.write('sd:cnc', 'home.yaml', bytes(1, 2)));
        const put = database.content_totals.put;
        try {
            database.content_totals.put = () => { throw new Error('injected quota failure'); };
            expect((await files.write('sd:cnc', 'home.yaml', bytes(4))).ok).toBe(false);
        } finally {
            database.content_totals.put = put;
        }
        expect(unwrap(await files.read('sd:cnc', 'home.yaml', 2))).toEqual(bytes(1, 2));
        expect(await database.content_totals.get('sd:cnc')).toMatchObject({ files: 1, bytes: 2 });
    });
});

describe('remote reads and local edits', () => {
    it.each(['persistent', 'ephemeral'])('keeps the edit that arrived while a download ran in %s mode', async mode => {
        const { files } = storage();
        if (mode === 'ephemeral') files.use_ephemeral();
        let start!: () => void;
        let finish!: () => void;
        const started = new Promise<void>(resolve => { start = resolve; });
        const complete = new Promise<void>(resolve => { finish = resolve; });
        files.attach_remote('browser:http', async () => {
            start();
            await complete;
            return { ok: true, value: bytes(1) };
        });
        const reading = files.read('browser:http', 'home.yaml', 2);
        await started;
        unwrap(await files.write('browser:http', 'home.yaml', bytes(2)));
        finish();
        expect(unwrap(await reading)).toEqual(bytes(2));
        expect(files.generation('browser:http')).toBe(1);
        expect(unwrap(await files.read('browser:http', 'home.yaml', 2))).toEqual(bytes(2));
    });

    it('coalesces reads from one owner without sharing mutable buffers', async () => {
        const { files } = storage();
        files.use_ephemeral();
        let calls = 0;
        files.attach_remote('browser:http', async () => {
            ++calls;
            return { ok: true, value: bytes(1) };
        });
        const [first, second] = await Promise.all([
            files.read('browser:http', 'home.yaml', 2),
            files.read('browser:http', 'home.yaml', 2),
        ]);
        unwrap(first).fill(3);
        expect(unwrap(second)).toEqual(bytes(1));
        expect(unwrap(await files.read('browser:http', 'home.yaml', 2))).toEqual(bytes(1));
        expect(calls).toBe(1);
    });

    it('aborts a detached source without aborting the caller', async () => {
        const { files } = storage();
        files.use_ephemeral();
        const caller = new AbortController();
        let request: AbortSignal | undefined;
        const detach = files.attach_remote('browser:http', async (_path, _limit, signal) => {
            request = signal;
            await Promise.resolve();
            if (signal.aborted) throw new Error('transport stopped');
            return { ok: true, value: bytes(1) };
        });
        const pending = files.read('browser:http', 'old.yaml', 2, caller.signal);
        detach();
        expect(request?.aborted).toBe(true);
        expect(caller.signal.aborted).toBe(false);
        expect(await pending).toMatchObject({ ok: false, error: { code: 'cancelled' } });
        expect(unwrap(await files.paths('browser:http'))).toEqual([]);
    });

    it('rejects a case alias supplied by a read-through source', async () => {
        const { files } = storage();
        unwrap(await files.write('browser:http', 'Home.yaml', bytes(1)));
        files.attach_remote('browser:http', async () => ({ ok: true, value: bytes(2) }));
        expect(await files.read('browser:http', 'home.yaml', 2)).toMatchObject({ ok: false, error: { code: 'path_collision' } });
        expect(unwrap(await files.paths('browser:http'))).toEqual(['Home.yaml']);
    });

    it('retires old remote reads when an interface folder is replaced', async () => {
        const { files } = storage();
        files.use_ephemeral();
        let finish!: () => void;
        const complete = new Promise<void>(resolve => { finish = resolve; });
        files.attach_remote('browser:http', async () => {
            await complete;
            return { ok: true, value: bytes(1) };
        });
        const reading = files.read('browser:http', 'old.yaml', 2);
        unwrap(await files.replace_interface('browser:http', [{ path: 'new.yaml', bytes: bytes(3) }]));
        finish();
        expect(await reading).toMatchObject({ ok: false, error: { code: 'cancelled' } });
        expect(unwrap(await files.paths('browser:http'))).toEqual(['new.yaml']);
        expect(await files.read('browser:http', 'old.yaml', 2)).toMatchObject({ ok: false, error: { code: 'content_missing' } });
    });

    it('keeps a cancelled response and an oversized response out of storage', async () => {
        const { files } = storage();
        files.use_ephemeral();
        const owner = new AbortController();
        files.attach_remote('browser:http', async () => ({ ok: true, value: bytes(1, 2, 3) }));
        const reading = files.read('browser:http', 'old.yaml', 3, owner.signal);
        owner.abort();
        expect((await reading).ok).toBe(false);
        expect((await files.read('browser:http', 'old.yaml', 1)).ok).toBe(false);
        expect(unwrap(await files.paths('browser:http'))).toEqual([]);
    });
});

describe('diagnostic history', () => {
 it('should persist late repeats to their own row across transactions and other writers', async () => {
  const { database } = storage();
  let time = 0;
  const repository = new DiagnosticRepository(database, () => ++time);
  const peer = new DiagnosticRepository(database, () => ++time);
  const error = { code: 'read', message: 'missing', retryable: true };
  repository.record('test', 'fetch', error);
  await repository.flush();
  const first = repository.snapshot();
  peer.record('peer', 'fetch', error);
  await peer.dispose();
  for (let i = 0; i < 10; ++i) repository.record('test', 'fetch', error);
  repository.record('test', 'open', error);
  await repository.flush();
  repository.record('test', 'open', error);
  await repository.dispose();
  expect(first[0]?.count).toBe(1);
  expect(first[0]?.id).toBeUndefined();
  expect(repository.snapshot().map(row => row.count)).toEqual([11, 2]);
  const rows = await database.diagnostics.orderBy('id').toArray();
  expect(rows.map(row => [row.component, row.operation, row.count, row.last_ms])).toEqual([
   ['test', 'fetch', 11, 12], ['peer', 'fetch', 1, 2], ['test', 'open', 2, 14],
  ]);
 });

 it('should retain immutable subscriber snapshots and persist one bounded burst in order', async () => {
  const { database } = storage();
  let time = 0;
  const repository = new DiagnosticRepository(database, () => ++time, 3);
  const report = (message: string): void => repository.record('test', 'read', { code: 'read', message, retryable: true });
  report('first');
  const first = repository.snapshot();
  expect(repository.snapshot()).toBe(first);
  expect(Object.isFrozen(first)).toBe(true);
  expect(Object.isFrozen(first[0])).toBe(true);
  report('first');
  const updated = repository.snapshot();
  expect(first[0]?.count).toBe(1);
  expect(updated[0]?.count).toBe(2);
  report('second');
  report('third');
  report('fourth');
  report('fourth');
  await repository.dispose();
  report('closed');
  const records = await database.diagnostics.orderBy('id').toArray();
  expect(records.map(row => [row.message, row.count, row.last_ms])).toEqual([
   ['second', 1, 3], ['third', 1, 4], ['fourth', 2, 6],
  ]);
  expect(repository.snapshot().map(row => row.message)).toEqual(records.map(row => row.message));
  const reopened = new DiagnosticRepository(database, () => ++time, 3);
  reopened.record('test', 'save', { code: 'failed', message: 'last', retryable: false });
  await reopened.dispose();
  expect((await database.diagnostics.orderBy('id').toArray()).map(row => row.message)).toEqual(['third', 'fourth', 'last']);
 });
});

describe('reopening stored dependencies', () => {
 it.each(['ephemeral', 'persistent'])('should report the first missing or oversized file in %s mode', async mode => {
  const { files } = storage();
  if (mode === 'ephemeral') files.use_ephemeral();
  const id = 'sd:cnc';
  const owner = new AbortController();
  const check = (paths: string[]) => files.check_required({ interface_id: id, paths, max_bytes: 3, signal: owner.signal });
  unwrap(await files.replace_interface(id, [{ path: 'a.yaml', bytes: bytes(1) }, { path: 'b.yaml', bytes: bytes(2, 3, 4, 5) }]));
  expect(await check(['a.yaml'])).toEqual({ ok: true, value: undefined });
  expect(await check(['a.yaml', 'shared/c.yaml', 'b.yaml'])).toMatchObject({
   ok: false, error: { code: 'content_missing', message: expect.stringContaining('shared/c.yaml') },
  });
  expect(await check(['b.yaml', 'missing.yaml'])).toMatchObject({ ok: false, error: { code: 'byte_limit' } });
  let calls = 0;
  files.attach_remote(id, async () => ({ ok: true, value: bytes(++calls) }));
  expect((await check(['a.yaml', 'shared/c.yaml'])).ok).toBe(true);
  expect((await check(['shared/c.yaml'])).ok).toBe(true);
  expect(calls).toBe(1);
  owner.abort();
  expect(await check(['new.yaml'])).toMatchObject({ ok: false, error: { code: 'cancelled' } });
  expect(calls).toBe(1);
  files.dispose();
 });
});

describe('storage ownership on edits', () => {
 it.each(['ephemeral', 'persistent'])('should isolate Buffer views and omit equal writes in %s mode', async mode => {
  const { files } = storage();
  if (mode === 'ephemeral') files.use_ephemeral();
  const id = 'sd:cnc';
  const path = 'home.yaml';
  unwrap(await files.replace_interface(id, [{ path, bytes: bytes(1, 2) }]));
  const edits: number[][] = [];
  files.attach_mirror(id, async (_path, content) => { edits.push([...content]); });
  const input = Buffer.from([8, 3, 4, 9]);
  const result = unwrap(await files.update(id, path, () => ({ ok: true, value: input.subarray(1, 3) })));
  input.fill(0);
  expect([...result.bytes]).toEqual([3, 4]);
  result.bytes.fill(7);
  expect([...unwrap(await files.read(id, path, 2))]).toEqual([3, 4]);
  const revision = files.generation(id);
  const equal = unwrap(await files.update(id, path, current => ({ ok: true, value: current })));
  expect(equal.changed).toBe(false);
  expect(files.generation(id)).toBe(revision);
  expect(edits).toEqual([[3, 4]]);
  files.dispose();
 });
});
