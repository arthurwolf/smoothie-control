import { indexedDB, IDBKeyRange } from 'fake-indexeddb';
import Dexie from 'dexie';
const original_dependencies = { ...Dexie.dependencies };
import { afterEach, describe, expect, it } from 'bun:test';
import type { ActivationPlan, Result } from '@smoothie-control/contracts';
import { BrowserDatabase } from '../storage/browser_database';
import { PackageRepository } from '../content/package_repository';
import { ActivationStore } from '../content/activation_store';
import { DEFAULT_PACKAGE_LIMITS } from '../content/source';
import { SettingsRepository } from '../storage/settings_repository';

const databases: BrowserDatabase[] = [];
function unwrap<T>(result: Result<T>): T { if (!result.ok) throw new Error(`${result.error.code}: ${result.error.message}`); return result.value; }
function storage() {
 Dexie.dependencies.indexedDB = indexedDB; Dexie.dependencies.IDBKeyRange = IDBKeyRange;
 const database = new BrowserDatabase(`test-browser-${crypto.randomUUID()}`, () => undefined); databases.push(database);
 const repository = new PackageRepository(database, DEFAULT_PACKAGE_LIMITS, crypto);
 return { database, repository, activation: new ActivationStore(repository) };
}
async function candidate(repository: PackageRepository, revision: string, previous_revision?: string): Promise<ActivationPlan> {
 // Synthetic byte inventory tests storage only; it is not authored product content.
 const manifest = new TextEncoder().encode(`test manifest ${revision}`); const bytes = new Uint8Array([1, 2, 3]);
 unwrap(await repository.stage(revision, manifest)); const file = unwrap(await repository.store_file(revision, 'test.bin', bytes));
 return { revision, previous_revision, package_id: 'synthetic-storage-test', package_version: '1.0.0', manifest_digest: await repository.digest(manifest), files: [{ path: file.path, byte_length: bytes.length, sha256: file.sha256, media_type: 'application/octet-stream' }] };
}
afterEach(async () => { for (const database of databases.splice(0)) { database.close(); await database.delete(); } Object.assign(Dexie.dependencies, original_dependencies); });

describe('transactional package activation', () => {
 it('should publish only one concurrent candidate and preserve the prior revision after reload', async () => {
  const { database, repository, activation } = storage();
  unwrap(await activation.publish(await candidate(repository, 'first'), 0));
  const second = await candidate(repository, 'second', 'first'); const third = await candidate(repository, 'third', 'first');
  const results = await Promise.all([activation.publish(second, 1), activation.publish(third, 1)]);
  expect(results.filter(result => result.ok)).toHaveLength(1);
  const selected = unwrap(await activation.current()); expect(selected?.generation).toBe(2); expect(selected?.previous_revision).toBe('first');
  database.close(); await database.open(); const recovered = unwrap(await new ActivationStore(repository).recover());
  expect(recovered.verified).toBe(true); expect(recovered.previous_available).toBe(true);
  expect(unwrap(await activation.select_existing('first', 2))).toBeUndefined(); expect(unwrap(await activation.current())?.revision).toBe('first');
  repository.dispose();
 });
 it('should refuse corrupt candidate bytes without changing the active pointer', async () => {
  const { database, repository, activation } = storage(); unwrap(await activation.publish(await candidate(repository, 'first'), 0));
  const plan = await candidate(repository, 'corrupt', 'first'); const file = (await database.files.get(['corrupt', 'test.bin']))!;
  await database.files.put({ ...file, bytes: new Uint8Array([9, 9, 9]) });
  expect((await activation.publish(plan, 1)).ok).toBe(false); expect(unwrap(await activation.current())?.revision).toBe('first');
  expect((await repository.read_slice('corrupt', 'test.bin', 0, 1)).ok).toBe(false); repository.dispose();
 });
 it('should copy buffers, reject case collisions and refuse mutation of active revisions', async () => {
  const { repository, activation } = storage(); const plan = await candidate(repository, 'first'); unwrap(await activation.publish(plan, 0));
  const read = unwrap(await repository.read('first', 'test.bin', 3)); read[0] = 99;
  expect([...unwrap(await repository.read('first', 'test.bin', 3))]).toEqual([1, 2, 3]);
  expect((await repository.store_file('first', 'test.bin', new Uint8Array([5]))).ok).toBe(false);
  await candidate(repository, 'staged'); expect((await repository.store_file('staged', 'TEST.bin', new Uint8Array([1]))).ok).toBe(false);
  repository.dispose();
 });
 it('should apply the same predecessor checks in explicit temporary storage', async () => {
  const { repository, activation } = storage(); repository.use_ephemeral();
  unwrap(await activation.publish(await candidate(repository, 'first'), 0));
  const wrong = await candidate(repository, 'wrong', 'unrelated');
  expect((await activation.publish(wrong, 1)).ok).toBe(false); expect(unwrap(await activation.current())?.revision).toBe('first');
  repository.dispose();
 });
 it('should validate persisted settings after reopening and reject malformed activation metadata', async () => {
  const { database, repository, activation } = storage(); const settings = new SettingsRepository(database);
  unwrap(await settings.write({ theme: 'blueprint-dark', density: 1.5, sound: false, volume: 0.7 }));
  database.close(); await database.open(); expect(unwrap(await settings.read()).theme).toBe('blueprint-dark');
  await database.settings.put({ key: 'appearance.v1', version: 1, value: '{"theme":"light","density":null,"sound":true,"volume":1}' });
  expect((await settings.read()).ok).toBe(false);
  await database.activations.put({ slot: 'current', revision: 'invalid', generation: -1 }); expect((await activation.recover()).ok).toBe(false); repository.dispose();
 });
});
