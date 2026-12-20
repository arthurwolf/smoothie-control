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
