import { describe, expect, it } from 'bun:test';
import { AssetCache } from '../render/asset_cache';
import { AudioService } from '../platform/audio_service';
import { ContentFiles } from '../content/content_files';
import { BrowserDatabase } from '../storage/browser_database';
import { DEFAULT_PACKAGE_LIMITS } from '../content/source';

/** Explicit temporary content storage holding one synthetic PNG header of the given dimensions. */
async function image_repository(width: number, height: number): Promise<ContentFiles> {
 const repository = new ContentFiles(new BrowserDatabase(`unused-ephemeral-${crypto.randomUUID()}`, () => undefined), DEFAULT_PACKAGE_LIMITS); repository.use_ephemeral();
 const bytes = new Uint8Array(24); const view = new DataView(bytes.buffer); view.setUint32(0, 0x89504e47); view.setUint32(16, width); view.setUint32(20, height);
 const stored = await repository.replace_interface('browser:test-image', [{ path: 'test.png', bytes }]); if (!stored.ok) throw new Error(stored.error.code);
 return repository;
}
describe('image and audio resource budgets', () => {
 it('should refuse a compressed pixel bomb before entering the native decoder', async () => {
  const repository = await image_repository(10000, 10000); let decodes = 0;
  const cache = new AssetCache(repository, async () => { decodes++; throw new Error('Unexpected decode'); }, { createObjectURL: () => 'blob:test', revokeObjectURL() {} }, 1024, () => undefined);
  const acquired = await cache.acquire({ interface_id: 'browser:test-image', path: 'test.png' });
  expect(acquired.ok).toBe(false); expect(decodes).toBe(0); cache.dispose(); repository.dispose();
 });
 it('should share decodes and release bitmap and URL exactly once', async () => {
  const repository = await image_repository(2, 2); let decodes = 0; let closed = 0; const revoked: string[] = []; const changed: {interface_id:string;path:string}[] = [];
  const bitmap = { width: 2, height: 2, close() { closed++; } } as ImageBitmap;
  const cache = new AssetCache(repository, async () => { decodes++; return bitmap; }, { createObjectURL: () => 'blob:test', revokeObjectURL: url => { revoked.push(url); } }, 1024, reference => { changed.push(reference); });
  const reference = { interface_id: 'browser:test-image', path: 'test.png' }; const [first, second] = await Promise.all([cache.acquire(reference), cache.acquire(reference)]);
  expect(first.ok && second.ok).toBe(true); expect(decodes).toBe(1); expect(changed).toEqual([reference]);
  if (first.ok) { first.value.release(); first.value.release(); } if (second.ok) second.value.release();
  cache.dispose(); cache.dispose(); expect(closed).toBe(1); expect(revoked).toEqual(['blob:test']); repository.dispose();
 });
 it('should retain current image dimensions when an older content generation is evicted', async () => {
  const repository = await image_repository(2, 2);
  const image = new Uint8Array(24); const view = new DataView(image.buffer);
  view.setUint32(0, 0x89504e47); view.setUint32(16, 2); view.setUint32(20, 2);
  const other = await repository.write('browser:test-image', 'other.png', image); expect(other.ok).toBe(true);
  const cache = new AssetCache(repository, async () => ({ width: 2, height: 2, close() {} }) as ImageBitmap,
   { createObjectURL: () => 'blob:test', revokeObjectURL() {} }, 8, () => undefined);
  const reference = { interface_id: 'browser:test-image', path: 'test.png' };
  const old = await cache.acquire(reference); expect(old.ok).toBe(true);
  const changed = await repository.write(reference.interface_id, reference.path, image); expect(changed.ok).toBe(true);
  expect(cache.metrics_for(reference)).toBeUndefined();
  const current = await cache.acquire(reference); expect(current.ok).toBe(true);
  if (old.ok) old.value.release();
  const third = await cache.acquire({ interface_id: reference.interface_id, path: 'other.png' }); expect(third.ok).toBe(true);
  expect(cache.metrics_for(reference)).toEqual({ width: 2, height: 2 });
  if (current.ok) current.value.release(); if (third.ok) third.value.release(); cache.dispose(); repository.dispose();
 });
 it('should close a late decoded bitmap without creating a URL after disposal', async () => {
  const repository = await image_repository(2, 2); let finish: ((bitmap: ImageBitmap) => void) | undefined; let started: (() => void) | undefined;
  const ready = new Promise<void>(resolve => { started = resolve; }); let closed = 0; let urls = 0;
  const cache = new AssetCache(repository, async () => { started!(); return await new Promise<ImageBitmap>(resolve => { finish = resolve; }); }, { createObjectURL: () => { urls++; return 'blob:late'; }, revokeObjectURL() {} }, 1024, () => undefined);
  const pending = cache.acquire({ interface_id: 'browser:test-image', path: 'test.png' }); await ready; cache.dispose();
  finish!({ width: 2, height: 2, close() { closed++; } } as ImageBitmap);
  expect((await pending).ok).toBe(false); expect(closed).toBe(1); expect(urls).toBe(0); repository.dispose();
 });
 it('should remain silent without permission and refuse playback after disposal', async () => {
  const repository = await image_repository(2, 2); let contexts = 0;
  const audio = new AudioService(() => { contexts++; throw new Error('Unexpected audio context'); }, repository);
  const request = { id: 'tone', tone: { frequency_hz: 440, duration_ms: 20 }, signal: new AbortController().signal };
  const muted = await audio.play(request); expect(muted.ok && muted.value).toEqual({ muted: true }); expect(contexts).toBe(0);
  audio.configure(true, 0.5); expect((await audio.play(request)).ok).toBe(false); expect(contexts).toBe(0);
  await audio.dispose(); expect((await audio.play(request)).ok).toBe(false); repository.dispose();
 });
});

describe('image revisions', () => {
    it('reuses an image after an unrelated edit and retires it on reimport', async () => {
        const repository = await image_repository(2, 2);
        const reference = { interface_id: 'browser:test-image', path: 'test.png' };
        let decodes = 0;
        const cache = new AssetCache(repository, async () => {
            ++decodes;
            return { width: 2, height: 2, close() {} } as ImageBitmap;
        }, { createObjectURL: () => 'blob:test', revokeObjectURL() {} }, 4, () => undefined);
        for (let i = 0; i < 10; ++i) {
            const acquired = await cache.acquire(reference);
            if (!acquired.ok) throw new Error(acquired.error.message);
            acquired.value.release();
            expect((await repository.write(reference.interface_id, 'home.yaml', Uint8Array.of(i))).ok).toBe(true);
        }
        expect(decodes).toBe(1);
        expect(cache.metrics_for(reference)).toEqual({ width: 2, height: 2 });
        expect((await repository.replace_interface(reference.interface_id, [])).ok).toBe(true);
        expect(cache.metrics_for(reference)).toBeUndefined();
        expect((await cache.acquire(reference)).ok).toBe(false);
        cache.dispose();
        repository.dispose();
    });

    it('discards obsolete pixels even when the replacement arrives during decoding', async () => {
        const repository = await image_repository(2, 2);
        const reference = { interface_id: 'browser:test-image', path: 'test.png' };
        let start!: () => void;
        let finish!: () => void;
        const started = new Promise<void>(resolve => { start = resolve; });
        const complete = new Promise<void>(resolve => { finish = resolve; });
        let closed = 0;
        let urls = 0;
        const cache = new AssetCache(repository, async () => {
            start();
            await complete;
            return { width: 2, height: 2, close() { ++closed; } } as ImageBitmap;
        }, { createObjectURL: () => { ++urls; return 'blob:test'; }, revokeObjectURL() {} }, 4, () => undefined);
        const pending = cache.acquire(reference);
        await started;
        expect((await repository.write(reference.interface_id, reference.path, new Uint8Array())).ok).toBe(true);
        finish();
        expect((await pending).ok).toBe(false);
        expect(closed).toBe(1);
        expect(urls).toBe(0);
        cache.dispose();
        repository.dispose();
    });

    it('keeps the first remote decode when a cache miss fills the local store', async () => {
        const repository = await image_repository(2, 2);
        const reference = { interface_id: 'browser:test-image', path: 'remote.png' };
        const file = await repository.read(reference.interface_id, 'test.png', 24);
        if (!file.ok) throw new Error(file.error.message);
        repository.attach_remote(reference.interface_id, async () => file);
        let decodes = 0;
        const cache = new AssetCache(repository, async () => {
            ++decodes;
            return { width: 2, height: 2, close() {} } as ImageBitmap;
        }, { createObjectURL: () => 'blob:test', revokeObjectURL() {} }, 4, () => undefined);
        for (let i = 0; i < 2; ++i) {
            const acquired = await cache.acquire(reference);
            if (!acquired.ok) throw new Error(acquired.error.message);
            acquired.value.release();
        }
        expect(decodes).toBe(1);
        cache.dispose();
        repository.dispose();
    });
});

describe('audio request ownership with a silent decoder', () => {
    it.each(['mute', 'cancel', 'abort', 'dispose'])('discards a delayed decode after %s', async mode => {
        let start!: () => void;
        let finish!: () => void;
        const started = new Promise<void>(resolve => { start = resolve; });
        const complete = new Promise<void>(resolve => { finish = resolve; });
        const bytes = Uint8Array.of(3, 5);
        let received: ArrayBuffer | undefined;
        let nodes = 0;
        const context = {
            state: 'running',
            resume: async () => undefined,
            close: async () => undefined,
            decodeAudioData: async (data: ArrayBuffer) => {
                received = data;
                start();
                await complete;
                return { duration: 1, numberOfChannels: 1, length: 10 };
            },
            createGain: () => { ++nodes; throw new Error('unexpected gain'); },
            createBufferSource: () => { ++nodes; throw new Error('unexpected player'); },
        } as unknown as AudioContext;
        const audio = new AudioService(() => context, { read: async () => ({ ok: true, value: bytes }) });
        audio.configure(true, 0.4);
        expect((await audio.unlock()).ok).toBe(true);
        const owner = new AbortController();
        const asset = { interface_id: 'browser:test', path: 'example.wav' };
        const pending = audio.play({ asset, id: 'notice', signal: owner.signal });
        await started;
        if (mode === 'cancel') audio.cancel('notice');
        if (mode === 'abort') owner.abort();
        if (mode === 'dispose') await audio.dispose();
        if (mode === 'mute') {
            audio.configure(false, 0);
            audio.configure(true, 0.4);
        }
        finish();
        expect(await pending).toMatchObject({ ok: false, error: { code: 'cancelled' } });
        expect(nodes).toBe(0);
        expect(received).toBe(bytes.buffer);
        if (mode !== 'dispose') await audio.dispose();
    });

    it('releases the slot when a file read is cancelled', async () => {
        let reader_signal: AbortSignal | undefined;
        const context = { state: 'running', resume: async () => undefined, close: async () => undefined } as unknown as AudioContext;
        const audio = new AudioService(() => context, {
            read: async (_interface, _path, _limit, signal) => {
                reader_signal = signal;
                return { ok: false, error: { code: 'unavailable', message: 'No file', retryable: false } };
            },
        }, 256, 1);
        audio.configure(true, 0.4);
        await audio.unlock();
        const request = { id: 'notice', asset: { interface_id: 'browser:test', path: 'example.wav' }, signal: new AbortController().signal };
        const pending = audio.play(request);
        audio.cancel(request.id);
        expect(reader_signal?.aborted).toBe(true);
        expect(await pending).toMatchObject({ ok: false, error: { code: 'cancelled' } });
        expect(await audio.play(request)).toMatchObject({ ok: false, error: { code: 'unavailable' } });
        await audio.dispose();
    });
});

describe('leaving a screen while its images load', () => {
    const reference = { interface_id: 'browser:test-image', path: 'test.png' };

    it('should detach a cancelled waiter while another screen still needs the file', async () => {
        const repository = await image_repository(2, 2);
        let start!: () => void;
        let finish!: () => void;
        const started = new Promise<void>(resolve => { start = resolve; });
        const complete = new Promise<void>(resolve => { finish = resolve; });
        let decodes = 0;
        const cache = new AssetCache(repository, async () => {
            ++decodes;
            start();
            await complete;
            return { width: 2, height: 2, close() {} } as ImageBitmap;
        }, { createObjectURL: () => 'blob:shared', revokeObjectURL() {} }, 4, () => undefined);
        const first = new AbortController();
        const obsolete = cache.acquire(reference, first.signal);
        const visible = cache.acquire(reference);
        await started;
        first.abort();
        expect(await obsolete).toMatchObject({ ok: false, error: { code: 'cancelled' } });
        finish();
        const result = await visible;
        expect(result.ok && result.value.asset.url).toBe('blob:shared');
        expect(decodes).toBe(1);
        if (result.ok) result.value.release();
        cache.dispose();
        repository.dispose();
    });

    it('should close a late bitmap and avoid creating a URL when the last screen leaves', async () => {
        const repository = await image_repository(2, 2);
        let start!: () => void;
        let finish!: (bitmap: ImageBitmap) => void;
        let close!: () => void;
        const started = new Promise<void>(resolve => { start = resolve; });
        const closed = new Promise<void>(resolve => { close = resolve; });
        let urls = 0;
        const cache = new AssetCache(repository, () => new Promise<ImageBitmap>(resolve => {
            finish = resolve;
            start();
        }), { createObjectURL: () => String(++urls), revokeObjectURL() {} }, 4, () => undefined);
        const screen = new AbortController();
        const loading = cache.acquire(reference, screen.signal);
        await started;
        screen.abort();
        expect(await loading).toMatchObject({ ok: false, error: { code: 'cancelled' } });
        finish({ width: 2, height: 2, close } as ImageBitmap);
        await closed;
        expect(urls).toBe(0);
        expect(cache.metrics_for(reference)).toBeUndefined();
        cache.dispose();
        repository.dispose();
    });

    it('should retire a queued read before accessing the file and allow a fresh request', async () => {
        const repository = await image_repository(2, 2);
        let reads = 0;
        const cache = new AssetCache({
            generation: () => 1,
            read: (...args) => { ++reads; return repository.read(...args); },
        }, async () => ({ width: 2, height: 2, close() {} } as ImageBitmap),
        { createObjectURL: () => 'blob:retry', revokeObjectURL() {} }, 4, () => undefined);
        const screen = new AbortController();
        const retired = cache.acquire(reference, screen.signal);
        screen.abort();
        const already_retired = cache.acquire(reference, screen.signal);
        const retry = cache.acquire(reference);
        expect((await retired).ok).toBe(false);
        expect((await already_retired).ok).toBe(false);
        const fresh = await retry;
        expect(fresh.ok).toBe(true);
        if (fresh.ok) fresh.value.release();
        expect(reads).toBe(1);
        cache.dispose();
        repository.dispose();
    });
});
