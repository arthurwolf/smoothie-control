// External
import { indexedDB, IDBKeyRange } from 'fake-indexeddb';
import Dexie from 'dexie';
import { afterEach, expect, it } from 'bun:test';
// Ours
import { ContentFiles } from '../content/content_files';
import { DEFAULT_PACKAGE_LIMITS } from '../content/source';
import { BrowserDatabase } from '../storage/browser_database';

const original_dependencies = { ...Dexie.dependencies };
const names: string[] = [];
afterEach(async () => { for (const name of names.splice(0)) await Dexie.delete(name); Object.assign(Dexie.dependencies, original_dependencies); });

/** Write a database exactly as the removed revision store did (schema version 1) and return its name. */
async function legacy_database(): Promise<string> {
 Dexie.dependencies.indexedDB = indexedDB; Dexie.dependencies.IDBKeyRange = IDBKeyRange;
 const name = `migration-${crypto.randomUUID()}`; names.push(name);
 const legacy = new Dexie(name);
 legacy.version(1).stores({ packages: 'package_id', revisions: 'revision,state', files: '[revision+path],revision', activations: 'slot', settings: 'key', diagnostics: '++id,now_ms' });
 await legacy.table('revisions').add({ revision: 'r1', state: 'active', manifest_bytes: new Uint8Array([1]) });
 await legacy.table('files').add({ revision: 'r1', path: 'home.yaml', sha256: 'aa', bytes: new Uint8Array([2]) });
 await legacy.table('activations').put({ slot: 'current', revision: 'r1', generation: 1 });
 await legacy.table('packages').put({ package_id: 'legacy.package', selected_revision: 'r1' });
 await legacy.table('settings').put({ key: 'appearance.v1', version: 1, value: '{"theme":"light"}' });
 legacy.close();
 return name;
}

it('should open a version 1 database with revision rows with an empty content file map and undo store', async () => {
 const name = await legacy_database();
 const database = new BrowserDatabase(name, () => undefined);
 await database.open();
 expect(database.verno).toBe(4);
 expect(await database.content_files.count()).toBe(0);
 expect(database.tables.map(table => table.name).sort()).toEqual(['content_files', 'content_totals', 'diagnostics', 'screen_edit_undo', 'screen_overrides', 'settings']);
 // Unrelated preferences survive the migration.
 expect((await database.settings.get('appearance.v1'))?.value).toBe('{"theme":"light"}');
 database.close();
});

it('should store content files by interface and path after migration', async () => {
 const name = await legacy_database();
 const database = new BrowserDatabase(name, () => undefined);
 await database.content_files.put({ interface_id: 'sd:cnc', path: 'home.yaml', bytes: new Uint8Array([7]), updated_at: 1 });
 database.close(); await database.open();
 expect((await database.content_files.get(['sd:cnc', 'home.yaml']))?.bytes).toEqual(new Uint8Array([7]));
 expect(await database.content_files.where('interface_id').equals('sd:cnc').count()).toBe(1);
 database.close();
});

it('preserves version 2 content while adding an empty undo store', async () => {
 Dexie.dependencies.indexedDB = indexedDB;
 Dexie.dependencies.IDBKeyRange = IDBKeyRange;
 const name = `migration-${crypto.randomUUID()}`;
 names.push(name);
 const previous = new Dexie(name);
 previous.version(2).stores({ content_files: '[interface_id+path],interface_id', settings: 'key', diagnostics: '++id,now_ms' });
 const key = ['sd:cnc', 'home.yaml'];
 const bytes = new Uint8Array([9]);
 await previous.table('content_files').put({ interface_id: key[0], path: key[1], bytes, updated_at: 1 });
 previous.close();
 const database = new BrowserDatabase(name, () => undefined);
 try {
  expect((await database.content_files.get(['sd:cnc', 'home.yaml']))?.bytes).toEqual(bytes);
  expect(await database.screen_edit_undo.count()).toBe(0);
 } finally {
  database.close();
 }
});

it('preserves version 3 undo data and counts existing files before admitting another', async () => {
    Dexie.dependencies.indexedDB = indexedDB;
    Dexie.dependencies.IDBKeyRange = IDBKeyRange;
    const name = `migration-${crypto.randomUUID()}`;
    names.push(name);
    const previous = new Dexie(name);
    previous.version(3).stores({
        content_files: '[interface_id+path],interface_id',
        settings: 'key',
        diagnostics: '++id,now_ms',
        screen_edit_undo: '[interface_id+path],interface_id',
        screen_overrides: '[interface_id+path+tuple_sha256],[interface_id+path],interface_id',
    });
    const interface_id = 'sd:cnc';
    const path = 'home.yaml';
    const prior = { interface_id, path, bytes: Uint8Array.of(9), updated_at: 1 };
    const edit_id = 'legacy-edit';
    await previous.table('content_files').put({ ...prior, bytes: Uint8Array.of(1, 2, 3), edit_id });
    await previous.table('screen_edit_undo').put({ interface_id, path, prior, edit_id });
    previous.close();
    const database = new BrowserDatabase(name, () => undefined);
    const files = new ContentFiles(database, { ...DEFAULT_PACKAGE_LIMITS, max_package_bytes: 3 });
    try {
        expect(await database.content_totals.count()).toBe(0);
        expect(await files.write(interface_id, 'more.yaml', Uint8Array.of(4))).toMatchObject({ ok: false, error: { code: 'byte_limit' } });
        expect((await files.undo_screen_edit({ interface_id, path, edit_id })).ok).toBe(true);
        expect(await database.content_totals.get(interface_id)).toEqual({ interface_id, files: 1, bytes: 1 });
        expect((await files.write(interface_id, 'more.yaml', Uint8Array.of(4, 5))).ok).toBe(true);
        expect(await database.content_totals.get(interface_id)).toEqual({ interface_id, files: 2, bytes: 3, names_id: expect.any(String) });
        expect((await database.content_files.get([interface_id, path]))?.bytes).toEqual(prior.bytes);
    } finally {
        database.close();
    }
});
