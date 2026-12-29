// External
import {indexedDB,IDBKeyRange} from 'fake-indexeddb';
import Dexie from 'dexie';
import {afterEach,expect,it} from 'bun:test';
import {DEFAULT_LIMITS,type Result} from '@smoothie-control/contracts';
// Ours
import {BrowserDatabase} from '../storage/browser_database';
import {ContentFiles} from '../content/content_files';
import {DEFAULT_PACKAGE_LIMITS} from '../content/source';
import {ScreenEditService} from '../content/screen_edit_service';

const databases:BrowserDatabase[]=[];const original={...Dexie.dependencies};
const encode=(text:string)=>new TextEncoder().encode(text);
const decode=(bytes:Uint8Array)=>new TextDecoder().decode(bytes);
const source=`# Authored source\nschema_version: "0.1"\nid: home\nroot:\n  id: amount\n  kind: number_input\n  value: 10\n  step: 1 # preserve comment\n`;
const required=<T>(result:Result<T>):T=>{if(!result.ok)throw Error(result.error.message);return result.value;};
const INTERFACE='browser:edit-fixture';
async function fixture(authored=source){
 Dexie.dependencies.indexedDB=indexedDB;Dexie.dependencies.IDBKeyRange=IDBKeyRange;
 const database=new BrowserDatabase(`screen-edit-${crypto.randomUUID()}`,()=>undefined);databases.push(database);
 const content_files=new ContentFiles(database,DEFAULT_PACKAGE_LIMITS);
 required(await content_files.replace_interface(INTERFACE,[{path:'package.yaml',bytes:encode('schema_version: "0.1"\npackage_id: edit.fixture\npackage_version: "1"\nentry_screen: home.yaml\n')},{path:'home.yaml',bytes:encode(authored)},{path:'unchanged.bin',bytes:new Uint8Array([0,7,255])}]));
 return {database,content_files,service:new ScreenEditService(content_files,{limits:DEFAULT_LIMITS})};
}
afterEach(async()=>{for(const database of databases.splice(0)){database.close();await database.delete();}Object.assign(Dexie.dependencies,original);});
const request={interface_id:INTERFACE,path:'home.yaml',customization:{screen_id:'home',node_id:'amount',change:{kind:'increment' as const,step:0.25}}};

it('writes and preserves a customization in the content row of the same interface',async()=>{
 const {database,content_files,service}=await fixture();
 const rows_before=await database.content_files.count();
 const saved=required(await service.apply(request));
 expect(saved).toMatchObject({interface_id:INTERFACE,path:'home.yaml',changed:true});
 const expected=source.replace('step: 1 #','step: 0.25 #');
 expect(decode(saved.bytes)).toBe(expected);
 const row=await database.content_files.get([INTERFACE,'home.yaml']);
 expect(row&&decode(row.bytes)).toBe(expected);
 expect(await database.content_files.count()).toBe(rows_before);
 expect(database.tables.map(table=>table.name).sort()).toEqual(['content_files','content_totals','diagnostics','screen_edit_undo','screen_overrides','settings']);
 expect(required(await content_files.read(INTERFACE,'unchanged.bin',100))).toEqual(new Uint8Array([0,7,255]));
 database.close();await database.open();
 expect(decode(required(await content_files.read(INTERFACE,'home.yaml',10000)))).toBe(expected);
 const imported = {path:'home.yaml',bytes:encode(source)};
 required(await content_files.replace_interface(INTERFACE,[imported]));
 expect(decode(required(await content_files.read(INTERFACE,'home.yaml',10000)))).toBe(expected);
 expect(await database.screen_edit_undo.count()).toBe(1);
});
it('commits reordered authored YAML blocks and keeps the exact order after reopening',async()=>{
 const authored=`schema_version: "0.1"\nid: home\nroot:\n  id: actions\n  kind: container\n  children:\n    - id: first\n      kind: button\n      text: First # keep this note\n    - id: second\n      kind: button\n      text: Second\n    - id: third\n      kind: button\n      text: Third\n`;
 const {database,content_files,service}=await fixture(authored);
 const saved=required(await service.apply({interface_id:INTERFACE,path:'home.yaml',customization:{screen_id:'home',node_id:'actions',change:{kind:'reorder',ids:['third','first','second']}}}));
 const expected=`schema_version: "0.1"\nid: home\nroot:\n  id: actions\n  kind: container\n  children:\n    - id: third\n      kind: button\n      text: Third\n    - id: first\n      kind: button\n      text: First # keep this note\n    - id: second\n      kind: button\n      text: Second\n`;
 expect(saved.changed).toBe(true);
 database.close();await database.open();
 expect(decode(required(await content_files.read(INTERFACE,'home.yaml',10000)))).toBe(expected);
});
it('applies successive edits to the stored file and leaves a repeated edit unwritten',async()=>{
 const {content_files,service}=await fixture();
 required(await service.apply(request));
 const second=required(await service.apply({...request,customization:{...request.customization,change:{kind:'increment',step:0.5}}}));
 expect(second.changed).toBe(true);expect(decode(second.bytes)).toBe(source.replace('step: 1 #','step: 0.5 #'));
 const generation=content_files.generation(INTERFACE);
 const repeated=required(await service.apply({...request,customization:{...request.customization,change:{kind:'increment',step:0.5}}}));
 expect(repeated.changed).toBe(false);expect(content_files.generation(INTERFACE)).toBe(generation);
});
it('serializes concurrent edits of one file: both commit in order against the stored bytes',async()=>{
 const {content_files,service}=await fixture();
 const results=await Promise.all([service.apply(request),service.apply({...request,customization:{...request.customization,change:{kind:'increment',step:0.5}}})]);
 expect(results.every(result=>result.ok&&result.value.changed)).toBe(true);
 const stored=decode(required(await content_files.read(INTERFACE,'home.yaml',10000)));
 expect(results.some(result=>result.ok&&decode(result.value.bytes)===stored)).toBe(true);
});
it('keeps the stored file on a storage failure and refuses metadata, missing files and temporary storage',async()=>{
 const {database,content_files,service}=await fixture();
 const reject_write=()=>{throw new DOMException('Simulated full storage','QuotaExceededError');};
 database.content_files.hook('updating',reject_write);
 const failed=await service.apply(request);
 database.content_files.hook('updating').unsubscribe(reject_write);
 expect(failed.ok).toBe(false);
 expect(decode(required(await content_files.read(INTERFACE,'home.yaml',10000)))).toBe(source);
 expect((await service.apply({...request,path:'package.yaml'})).ok).toBe(false);
 expect((await service.apply({...request,path:'absent.yaml'})).ok).toBe(false);
 expect((await service.apply({...request,path:'unchanged.bin'})).ok).toBe(false);
 content_files.use_ephemeral();expect((await service.apply(request)).ok).toBe(false);
});

it('publishes one competing AI edit, reads it after reopen, and restores the exact prior bytes', async () => {
 const { database, content_files } = await fixture();
 const publication = {
  interface_id: INTERFACE,
  source: { path: 'home.yaml', bytes: encode(source) },
  dependencies: [{ path: 'unchanged.bin', bytes: new Uint8Array([0, 7, 255]) }],
  candidate: encode(source.replace('step: 1', 'step: 2')),
 };
 const [saved, conflict] = await Promise.all([
  content_files.publish_screen_edit(publication),
  content_files.publish_screen_edit({ ...publication, candidate: encode(source.replace('step: 1', 'step: 3')) }),
 ]);
 const edit_id = required(saved);
 expect(conflict).toMatchObject({ ok: false, error: { code: 'edit_conflict' } });
 database.close();
 await database.open();
 expect(required(await content_files.read(INTERFACE, 'home.yaml', 10000))).toEqual(publication.candidate);
 required(await content_files.undo_screen_edit({ interface_id: INTERFACE, path: 'home.yaml', edit_id }));
 expect(required(await content_files.read(INTERFACE, 'home.yaml', 10000))).toEqual(publication.source.bytes);
 expect(await database.screen_edit_undo.count()).toBe(0);
});

it('rejects a changed dependency and rejects Undo after a later ordinary write', async () => {
 const { content_files, database } = await fixture();
 const publication = {
  interface_id: INTERFACE,
  source: { path: 'home.yaml', bytes: encode(source) },
  dependencies: [{ path: 'unchanged.bin', bytes: new Uint8Array([1]) }],
  candidate: encode(source.replace('step: 1', 'step: 2')),
 };
 expect(await content_files.publish_screen_edit(publication)).toMatchObject({ ok: false, error: { code: 'edit_conflict' } });
 expect(await database.screen_edit_undo.count()).toBe(0);
 const edit_id = required(await content_files.publish_screen_edit({ ...publication, dependencies: [] }));
 required(await content_files.write(INTERFACE, 'home.yaml', publication.candidate));
 expect(await content_files.undo_screen_edit({ interface_id: INTERFACE, path: 'home.yaml', edit_id })).toMatchObject({ ok: false, error: { code: 'edit_conflict' } });
});

it('persists Z-only source, surfaces a stale override after a base edit, and supports scoped undo', async () => {
 const authored = source.replace('id: home\n', 'id: home\nparameters:\n  axis: {values: [X, Y, Z], default: Z}\n  mode: {values: [fine, coarse], default: fine}\n');
 const { database, content_files, service } = await fixture(authored);
 const { identify_screen_parameters } = await import('@smoothie-control/core');
 const base = { path: 'home.yaml', bytes: encode(authored) };
 const identify = (axis: string) => required(identify_screen_parameters({
  source: base.bytes, path: base.path, arguments: { axis }, limits: DEFAULT_LIMITS,
 }));
 const request = { interface_id: INTERFACE, source: base, dependencies: [] };
 const identity = identify('Z');
 const read = (args: Readonly<Record<string, string>> = {}) => service.read_screen({
  interface_id: INTERFACE, path: base.path, max_bytes: 10000,
  arguments: args, signal: new AbortController().signal,
 });
 const candidate = encode(authored.replace('step: 1 #', 'step: 2 #'));
 const scoped = { ...request, candidate, override: { identity } };
 const edit_id = required(await content_files.publish_screen_edit(scoped));
 expect(await content_files.publish_screen_edit(scoped)).toMatchObject({ ok: false, error: { code: 'edit_conflict' } });
 database.close();
 await database.open();
 expect(required(await content_files.read(INTERFACE, base.path, 10000))).toEqual(base.bytes);
 expect(required(await read())).toEqual({ bytes: candidate, stale_override: false });
 expect(required(await read({ axis: 'Z', mode: 'fine' }))).toEqual({ bytes: candidate, stale_override: false });
 expect(required(await read({ mode: 'fine', axis: 'Z' }))).toEqual({ bytes: candidate, stale_override: false });
 expect(required(await read({ axis: 'Z', mode: 'coarse' }))).toEqual({ bytes: base.bytes, stale_override: false });
 for (const axis of ['X', 'Y']) {
  expect(required(await read({ axis }))).toEqual({ bytes: base.bytes, stale_override: false });
  expect(required(await content_files.resolve_screen_override({ ...request, identity: identify(axis) }))).toEqual({ state: 'absent' });
 }
 expect(required(await content_files.resolve_screen_override({ ...request, identity }))).toEqual({ state: 'active', edit_id, bytes: candidate });
 const key: [string, string, string] = [INTERFACE, base.path, identity.tuple_sha256];
 const saved = await database.screen_overrides.get(key);
 if (!saved) throw new Error('Expected persisted override record');
 const other_schema = required(identify_screen_parameters({
  source: encode(authored.replace('[X, Y, Z]', '[X, Z]')), path: base.path, arguments: {}, limits: DEFAULT_LIMITS,
 }));
 expect(other_schema.tuple_sha256).toBe(identity.tuple_sha256);
 expect(other_schema.schema_sha256).not.toBe(identity.schema_sha256);
 await database.screen_overrides.put({ ...saved, identity: other_schema });
 expect(required(await read())).toEqual({ bytes: base.bytes, stale_override: true });
 await database.screen_overrides.put(saved);
 const changed_base = { path: base.path, bytes: encode(authored.replace('step: 1 #', 'step: 3 #')) };
 const base_id = required(await content_files.publish_screen_edit({ ...request, candidate: changed_base.bytes }));
 expect(required(await read({ axis: 'Z' }))).toEqual({ bytes: changed_base.bytes, stale_override: true });
 expect(required(await content_files.resolve_screen_override({ ...request, source: changed_base, identity }))).toEqual({ state: 'stale', edit_id });
 expect(await content_files.undo_screen_override({ interface_id: INTERFACE, path: base.path, edit_id, identity })).toMatchObject({ ok: false, error: { code: 'edit_conflict' } });
 required(await content_files.undo_screen_edit({ interface_id: INTERFACE, path: base.path, edit_id: base_id }));
 required(await content_files.undo_screen_override({ interface_id: INTERFACE, path: base.path, edit_id, identity }));
 expect(required(await content_files.resolve_screen_override({ ...request, identity }))).toEqual({ state: 'absent' });
});

it('binds AI publication and Undo to the displayed source, tuple, and scope', async () => {
 const authored = source.replace('id: home\n', 'id: home\nparameters:\n  axis: {values: [X, Y, Z], default: Z}\n');
 const { service, content_files } = await fixture(authored);
 const target = {
  kind: 'open_screen_ai_editor' as const, session_id: 1, screen_instance_id: 2, interface_id: INTERFACE,
  path: 'home.yaml', parameters: { axis: 'Z' },
  content_sha256: new Bun.CryptoHasher('sha256').update(authored).digest('hex'),
 };
 expect(await service.capture_ai_edit({ ...target, content_sha256: 'stale' })).toMatchObject({ ok: false, error: { code: 'edit_conflict' } });
 const captured = required(await service.capture_ai_edit(target));
 const approved = {
  original: captured.effective, candidate: encode(authored.replace('step: 1 #', 'step: 2 #')),
  scope: 'current_version' as const, dependencies: [],
 };
 const edit_id = required(await captured.publish(approved));
 expect(required(await content_files.read(INTERFACE, 'home.yaml', 10000))).toEqual(encode(authored));
 const active_target = { ...target, content_sha256: new Bun.CryptoHasher('sha256').update(approved.candidate).digest('hex') };
 const active = required(await service.capture_ai_edit(active_target));
 expect(await active.publish({ ...approved, original: active.effective, scope: 'all_versions' })).toMatchObject({
  ok: false, error: { code: 'edit_conflict' },
 });
 required(await captured.undo('current_version', edit_id));
 expect(required(await service.capture_ai_edit(target)).effective).toEqual(encode(authored));
});

it('keeps a published base edit and its Undo across an unchanged package re-import', async () => {
 const { database, content_files } = await fixture();
 const base = { path: 'home.yaml', bytes: encode(source) };
 const candidate = encode(source.replace('step: 1 #', 'step: 2 #'));
 const edit_id = required(await content_files.publish_screen_edit({
  interface_id: INTERFACE, source: base, candidate, dependencies: [],
 }));
 required(await content_files.replace_interface(INTERFACE, [base]));
 expect(required(await content_files.read(INTERFACE, base.path, 10000))).toEqual(candidate);
 const canonical = { path: 'shared/machine-v1/preferences.yaml', bytes: encode(source.replace('id: home', 'id: shared-preferences')) };
 const alias = encode('schema_version: "0.1"\nid: home\nroot: {kind: text, id: notice, text: Update}\nextensions:\n  smoothie-control:route-alias: {kind: navigate, target: shared/machine-v1/preferences.yaml, arguments: {}}\n');
 expect(await content_files.replace_interface(INTERFACE, [{ ...base, bytes: alias }, canonical])).toMatchObject({
  ok: false, error: { code: 'edit_conflict' },
 });
 expect(required(await content_files.read(INTERFACE, base.path, 10000))).toEqual(candidate);
 expect(await content_files.read(INTERFACE, canonical.path, 10000)).toMatchObject({ok: false});
 expect(await database.screen_edit_undo.count()).toBe(1);
 required(await content_files.undo_screen_edit({ interface_id: INTERFACE, path: base.path, edit_id }));
 expect(required(await content_files.read(INTERFACE, base.path, 10000))).toEqual(base.bytes);
});

it('keeps exact-version edits and Undo independent for two consumers of one canonical source', async () => {
 const authored = source.replace('id: home\n', 'id: adjustment\nparameters:\n  axis: {values: [X, Z], default: X}\n');
 const {content_files, service} = await fixture();
 const {identify_screen_parameters} = await import('@smoothie-control/core');
 const base = {path: 'shared/machine-v1/adjustment.yaml', bytes: encode(authored)};
 const cnc = 'builtin:cnc';
 const laser = 'builtin:laser';
 for(const interface_id of [cnc, laser]) required(await content_files.replace_interface(interface_id, [base]));
 const arguments_ = {axis: 'Z'};
 const identity = required(identify_screen_parameters({
  source: base.bytes, path: base.path, arguments: arguments_, limits: DEFAULT_LIMITS,
 }));
 const candidate = encode(authored.replace('step: 1 #', 'step: 2 #'));
 const edit_id = required(await content_files.publish_screen_edit({
  interface_id: cnc, source: base, candidate, dependencies: [], override: {identity},
 }));
 const read = (interface_id: string) => service.read_screen({
  interface_id, path: base.path, max_bytes: 10000, arguments: arguments_, signal: new AbortController().signal,
 });
 expect(required(await read(cnc)).bytes).toEqual(candidate);
 expect(required(await read(laser)).bytes).toEqual(base.bytes);
 required(await content_files.undo_screen_override({interface_id: cnc, path: base.path, edit_id, identity}));
 expect(required(await read(cnc)).bytes).toEqual(base.bytes);
 expect(required(await read(laser)).bytes).toEqual(base.bytes);
});

it('retains an exact-version edit across an unchanged import and reports it stale after a base update', async () => {
 const authored = source.replace('id: home\n', 'id: home\nparameters:\n  axis: {values: [X, Z], default: X}\n');
 const { database, content_files, service } = await fixture(authored);
 const { identify_screen_parameters } = await import('@smoothie-control/core');
 const base = { path: 'home.yaml', bytes: encode(authored) };
 const identity = required(identify_screen_parameters({
  source: base.bytes, path: base.path, arguments: { axis: 'Z' }, limits: DEFAULT_LIMITS,
 }));
 const candidate = encode(authored.replace('step: 1 #', 'step: 2 #'));
 required(await content_files.publish_screen_edit({
  interface_id: INTERFACE, source: base, candidate, dependencies: [], override: { identity },
 }));
 required(await content_files.replace_interface(INTERFACE, [base]));
 const read = (axis: string) => service.read_screen({
  interface_id: INTERFACE, path: base.path, max_bytes: 10000,
  arguments: { axis }, signal: new AbortController().signal,
 });
 expect(required(await read('Z'))).toEqual({ bytes: candidate, stale_override: false });
 expect(required(await read('X'))).toEqual({ bytes: base.bytes, stale_override: false });
 const updated = { ...base, bytes: encode(authored.replace('step: 1 #', 'step: 3 #')) };
 required(await content_files.replace_interface(INTERFACE, [updated]));
 expect(required(await read('Z'))).toEqual({ bytes: updated.bytes, stale_override: true });
 expect(await content_files.replace_interface(INTERFACE, [])).toMatchObject({
  ok: false, error: { code: 'edit_conflict' },
 });
 expect(await database.screen_overrides.count()).toBe(1);
 expect(required(await read('Z'))).toEqual({ bytes: updated.bytes, stale_override: true });
});
