import { indexedDB, IDBKeyRange } from 'fake-indexeddb';
import Dexie from 'dexie';
import { afterEach, expect, it } from 'bun:test';
import { BrowserDatabase } from '../storage/browser_database';
import { GestureSettingsRepository } from '../storage/gesture_settings_repository';
import {FavoritesRepository} from '../storage/favorites_repository';
const original={...Dexie.dependencies};const databases:BrowserDatabase[]=[];
/** Every test owns a unique database and deletes only that database. */
function storage(){Dexie.dependencies.indexedDB=indexedDB;Dexie.dependencies.IDBKeyRange=IDBKeyRange;const database=new BrowserDatabase(`gesture-test-${crypto.randomUUID()}`,()=>undefined);databases.push(database);return {database,repository:new GestureSettingsRepository(database)};}
afterEach(async()=>{for(const database of databases.splice(0)){database.close();await database.delete();}Object.assign(Dexie.dependencies,original);});
it('restores scheme-specific bindings after reopening without modifying appearance',async()=>{
 const {database,repository}=storage();await database.settings.put({key:'appearance.v1',version:1,value:'original-appearance'});
 const defaults=await repository.read('two_button');expect(defaults.ok).toBe(true);if(!defaults.ok)return;
 const settings={...defaults.value,long_ms:900,bindings:{enter:{long:{kind:'none' as const}}}};
 expect((await repository.write('two_button',settings)).ok).toBe(true);
 database.close();await database.open();expect(await repository.read('two_button')).toEqual({ok:true,value:settings});
 expect((await database.settings.get('appearance.v1'))?.value).toBe('original-appearance');
 const encoder=await repository.read('encoder');expect(encoder.ok&&encoder.value.bindings.enter?.double?.kind).toBe('previous_screen');
});
it('rejects malformed values and preserves future-version settings on attempted save',async()=>{
 const {database,repository}=storage();const defaults=await repository.read('cross');if(!defaults.ok)throw Error('Defaults unavailable');
 expect((await repository.write('cross',{...defaults.value,gap_ms:0})).ok).toBe(false);
 expect(await database.settings.get('gestures.v1.cross')).toBeUndefined();
 await database.settings.put({key:'gestures.v1.cross',version:1,value:JSON.stringify({...defaults.value,version:2})});
 expect((await repository.read('cross')).ok).toBe(false);
 expect((await repository.write('cross',defaults.value)).ok).toBe(false);
 expect(JSON.parse((await database.settings.get('gestures.v1.cross'))!.value).version).toBe(2);
});
it('reports corrupt saved configuration and never silently resets it',async()=>{
 const {database,repository}=storage();await database.settings.put({key:'gestures.v1.cross',version:1,value:'{broken'});
 expect((await repository.read('cross')).ok).toBe(false);expect((await database.settings.get('gestures.v1.cross'))?.value).toBe('{broken');
});
it('refuses corrupt version-one objects and rolls back a failed write readback',async()=>{
 const {database,repository}=storage();const defaults=await repository.read('cross');if(!defaults.ok)throw Error('Missing defaults');
 await database.settings.put({key:'gestures.v1.cross',version:1,value:'{"version":1,"bindings":42}'});
 expect((await repository.write('cross',defaults.value)).ok).toBe(false);
 expect((await database.settings.get('gestures.v1.cross'))?.value).toBe('{"version":1,"bindings":42}');
 await database.settings.delete('gestures.v1.cross');expect((await repository.write('cross',defaults.value)).ok).toBe(true);
 const before=(await database.settings.get('gestures.v1.cross'))!;let reads=0;
 const fault=(record:typeof before|undefined)=>{reads++;return reads===2&&record?{...record,value:'injected-readback-fault'}:record;};
 database.settings.hook('reading',fault);
 expect((await repository.write('cross',{...defaults.value,long_ms:900})).ok).toBe(false);
 database.settings.hook('reading').unsubscribe(fault);
 expect(await database.settings.get('gestures.v1.cross')).toEqual(before);
});

it('persists favorite labels, targets and order across reopen without changing control or appearance preferences',async()=>{
 const {database}=storage(),repository=new FavoritesRepository(database);
 expect(await repository.read()).toEqual({ok:true,value:{version:1,entries:[]}});
 await database.settings.put({key:'appearance.v1',version:1,value:'untouched'});
 const entries=[{id:'park',label:'Park safely',action:{kind:'run_macro' as const,macro_id:'park'}},{id:'prepare',label:'Prepare',action:{kind:'open_screen' as const,path:'prepare.yaml'}}];
 expect((await repository.write({version:1,entries})).ok).toBe(true);
 database.close();await database.open();expect(await repository.read()).toEqual({ok:true,value:{version:1,entries}});
 expect((await repository.write({version:1,entries:[{...entries[1]!,label:'Preparation'},entries[0]!]})).ok).toBe(true);
 expect(await repository.read()).toEqual({ok:true,value:{version:1,entries:[{...entries[1]!,label:'Preparation'},entries[0]!]}});
 expect((await database.settings.get('appearance.v1'))?.value).toBe('untouched');
});
it('preserves corrupt and future favorites and rolls back failed authoritative readback',async()=>{
 const {database}=storage(),repository=new FavoritesRepository(database);
 const future={key:'favorites.v1',version:2,value:'future payload'};
 await database.settings.put(future);
 expect(await repository.read()).toMatchObject({ok:false,error:{code:'favorites_version',retryable:false}});
 expect(await repository.write({version:1,entries:[]})).toMatchObject({ok:false,error:{code:'favorites_version',retryable:false}});
 expect(await database.settings.get(future.key)).toEqual(future);
 for(const record of [{version:2,value:'{"version":2,"entries":[]}'},{version:1,value:'{broken'}]){
  await database.settings.put({key:'favorites.v1',...record});expect((await repository.read()).ok).toBe(false);expect((await repository.write({version:1,entries:[]})).ok).toBe(false);expect(await database.settings.get('favorites.v1')).toEqual({key:'favorites.v1',...record});
 }
 await database.settings.delete('favorites.v1');expect((await repository.write({version:1,entries:[]})).ok).toBe(true);
 const before=(await database.settings.get('favorites.v1'))!;let reads=0;
 const fault=(record:typeof before|undefined)=>++reads===2&&record?{...record,value:'fault'}:record;
 database.settings.hook('reading',fault);
 expect((await repository.write({version:1,entries:[{id:'home',label:'Home',action:{kind:'open_screen',path:'home.yaml'}}]})).ok).toBe(false);
 database.settings.hook('reading').unsubscribe(fault);expect(await database.settings.get('favorites.v1')).toEqual(before);
});
