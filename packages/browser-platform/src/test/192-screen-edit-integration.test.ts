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

it('writes the edited bytes into the content_files row of the same interface and creates no revision rows',async()=>{
 const {database,content_files,service}=await fixture();
 const rows_before=await database.content_files.count();
 const saved=required(await service.apply(request));
 expect(saved).toMatchObject({interface_id:INTERFACE,path:'home.yaml',changed:true});
 const expected=source.replace('step: 1 #','step: 0.25 #');
 expect(decode(saved.bytes)).toBe(expected);
 const row=await database.content_files.get([INTERFACE,'home.yaml']);
 expect(row&&decode(row.bytes)).toBe(expected);
 expect(await database.content_files.count()).toBe(rows_before);
 expect(database.tables.map(table=>table.name).sort()).toEqual(['content_files','diagnostics','settings']);
 expect(required(await content_files.read(INTERFACE,'unchanged.bin',100))).toEqual(new Uint8Array([0,7,255]));
 database.close();await database.open();
 expect(decode(required(await content_files.read(INTERFACE,'home.yaml',10000)))).toBe(expected);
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
