// External
import { indexedDB, IDBKeyRange } from 'fake-indexeddb';
import Dexie from 'dexie';
import { afterEach, describe, expect, it } from 'bun:test';
import type { Result } from '@smoothie-control/contracts';
// Ours
import { BrowserDatabase } from '../storage/browser_database';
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
