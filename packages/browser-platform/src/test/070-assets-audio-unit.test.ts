import { describe, expect, it } from 'bun:test';
import type { ActivationPlan } from '@smoothie-control/contracts';
import { AssetCache } from '../render/asset_cache';
import { AudioService } from '../platform/audio_service';
import { PackageRepository } from '../content/package_repository';
import { BrowserDatabase } from '../storage/browser_database';
import { DEFAULT_PACKAGE_LIMITS } from '../content/source';

async function image_repository(width: number, height: number): Promise<PackageRepository> {
 const repository = new PackageRepository(new BrowserDatabase(`unused-ephemeral-${crypto.randomUUID()}`, () => undefined), DEFAULT_PACKAGE_LIMITS, crypto); repository.use_ephemeral();
 const bytes = new Uint8Array(24); const view = new DataView(bytes.buffer); view.setUint32(0, 0x89504e47); view.setUint32(16, width); view.setUint32(20, height);
 await repository.stage('test-image', new Uint8Array()); const stored = await repository.store_file('test-image', 'test.png', bytes); if (!stored.ok) throw new Error(stored.error.code);
 const plan: ActivationPlan = { revision: 'test-image', package_id: 'synthetic-asset-test', package_version: '1.0.0', manifest_digest: await repository.digest(new Uint8Array()), files: [{ path: 'test.png', byte_length: bytes.length, sha256: stored.value.sha256, media_type: 'image/png' }] };
 await repository.mark_ephemeral(plan); return repository;
}
describe('image and audio resource budgets', () => {
 it('should refuse a compressed pixel bomb before entering the native decoder', async () => {
  const repository = await image_repository(10000, 10000); let decodes = 0;
  const cache = new AssetCache(repository, async () => { decodes++; throw new Error('Unexpected decode'); }, { createObjectURL: () => 'blob:test', revokeObjectURL() {} }, 1024, () => undefined);
  const acquired = await cache.acquire({ package_revision: 'test-image', path: 'test.png' });
  expect(acquired.ok).toBe(false); expect(decodes).toBe(0); expect(repository.is_pinned('test-image')).toBe(false); cache.dispose(); repository.dispose();
 });
 it('should share decodes and release bitmap, URL and revision pin exactly once', async () => {
  const repository = await image_repository(2, 2); let decodes = 0; let closed = 0; const revoked: string[] = [];
  const bitmap = { width: 2, height: 2, close() { closed++; } } as ImageBitmap;
  const cache = new AssetCache(repository, async () => { decodes++; return bitmap; }, { createObjectURL: () => 'blob:test', revokeObjectURL: url => { revoked.push(url); } }, 1024, () => undefined);
  const reference = { package_revision: 'test-image', path: 'test.png' }; const [first, second] = await Promise.all([cache.acquire(reference), cache.acquire(reference)]);
  expect(first.ok && second.ok).toBe(true); expect(decodes).toBe(1); expect(repository.is_pinned('test-image')).toBe(true);
  if (first.ok) { first.value.release(); first.value.release(); } if (second.ok) second.value.release();
  cache.dispose(); cache.dispose(); expect(closed).toBe(1); expect(revoked).toEqual(['blob:test']); expect(repository.is_pinned('test-image')).toBe(false); repository.dispose();
 });
 it('should close a late decoded bitmap without creating a URL after disposal', async () => {
  const repository = await image_repository(2, 2); let finish: ((bitmap: ImageBitmap) => void) | undefined; let started: (() => void) | undefined;
  const ready = new Promise<void>(resolve => { started = resolve; }); let closed = 0; let urls = 0;
  const cache = new AssetCache(repository, async () => { started!(); return await new Promise<ImageBitmap>(resolve => { finish = resolve; }); }, { createObjectURL: () => { urls++; return 'blob:late'; }, revokeObjectURL() {} }, 1024, () => undefined);
  const pending = cache.acquire({ package_revision: 'test-image', path: 'test.png' }); await ready; cache.dispose();
  finish!({ width: 2, height: 2, close() { closed++; } } as ImageBitmap);
  expect((await pending).ok).toBe(false); expect(closed).toBe(1); expect(urls).toBe(0); expect(repository.is_pinned('test-image')).toBe(false); repository.dispose();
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
