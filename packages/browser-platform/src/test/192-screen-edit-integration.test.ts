import {indexedDB,IDBKeyRange} from 'fake-indexeddb';
import Dexie from 'dexie';
import {afterEach,expect,it} from 'bun:test';
import {DEFAULT_LIMITS,type Result} from '@smoothie-control/contracts';
import {BrowserDatabase} from '../storage/browser_database';
import {PackageRepository} from '../content/package_repository';
import {ActivationStore} from '../content/activation_store';
import {DEFAULT_PACKAGE_LIMITS} from '../content/source';
import {ScreenEditService} from '../content/screen_edit_service';
const databases:BrowserDatabase[]=[];const original={...Dexie.dependencies};
const encode=(text:string)=>new TextEncoder().encode(text);
const source=`# Authored source\nschema_version: "0.1"\nid: home\nroot:\n  id: amount\n  kind: number_input\n  value: 10\n  step: 1 # preserve comment\n`;
const required=<T>(result:Result<T>):T=>{if(!result.ok)throw Error(result.error.message);return result.value;};
async function fixture(authored=source){
 Dexie.dependencies.indexedDB=indexedDB;Dexie.dependencies.IDBKeyRange=IDBKeyRange;
 const database=new BrowserDatabase(`screen-edit-${crypto.randomUUID()}`,()=>undefined);databases.push(database);
 const repository=new PackageRepository(database,DEFAULT_PACKAGE_LIMITS,crypto),activation=new ActivationStore(repository);
 const files=[{path:'home.yaml',bytes:encode(authored),media_type:'application/yaml'},{path:'unchanged.bin',bytes:new Uint8Array([0,7,255]),media_type:'application/octet-stream'}];
 const inventory=await Promise.all(files.map(async file=>({path:file.path,byte_length:file.bytes.length,sha256:await repository.digest(file.bytes),media_type:file.media_type})));
 const manifest=encode(JSON.stringify({schema_version:'0.1',package_id:'isolated-edit-fixture',package_version:'1',entry_screen:'home.yaml',files:inventory}));
 required(await repository.stage('original',manifest));for(const file of files)required(await repository.store_file('original',file.path,file.bytes));
 required(await activation.publish({revision:'original',package_id:'isolated-edit-fixture',package_version:'1',manifest_digest:await repository.digest(manifest),files:inventory},0));
 return {database,repository,activation,service:new ScreenEditService(repository,activation,{limits:DEFAULT_LIMITS,available_capabilities:[],new_revision:()=>`working-${crypto.randomUUID()}`})};
}
afterEach(async()=>{for(const database of databases.splice(0)){database.close();await database.delete();}Object.assign(Dexie.dependencies,original);});
const request={base_revision:'original',path:'home.yaml',customization:{screen_id:'home',node_id:'amount',change:{kind:'increment' as const,step:0.25}}};
it('publishes actual edited bytes in a validated working revision and recovers them after reopening',async()=>{
 const {database,repository,activation,service}=await fixture();const saved=required(await service.apply(request));
 expect(saved.changed).toBe(true);expect(saved.revision).not.toBe('original');expect(saved.base_revision).toBe('original');expect(saved.previous_revision).toBe('original');
 expect(new TextDecoder().decode(required(await repository.read(saved.revision,'home.yaml',10000)))).toBe(source.replace('step: 1 #','step: 0.25 #'));
 expect(required(await repository.read('original','home.yaml',10000))).toEqual(encode(source));
 expect(required(await repository.read(saved.revision,'unchanged.bin',10000))).toEqual(new Uint8Array([0,7,255]));
 database.close();await database.open();expect(required(await activation.recover()).verified).toBe(true);
 expect(required(await activation.current())?.revision).toBe(saved.revision);
});
it('commits reordered authored YAML blocks and recovers the exact order after reopening',async()=>{
 const authored=`schema_version: "0.1"\nid: home\nroot:\n  id: actions\n  kind: container\n  children:\n    - id: first\n      kind: button\n      text: First # keep this note\n    - id: second\n      kind: button\n      text: Second\n    - id: third\n      kind: button\n      text: Third\n`;
 const {database,repository,activation,service}=await fixture(authored);
 const saved=required(await service.apply({base_revision:'original',path:'home.yaml',customization:{screen_id:'home',node_id:'actions',change:{kind:'reorder',ids:['third','first','second']}}}));
 const expected=`schema_version: "0.1"\nid: home\nroot:\n  id: actions\n  kind: container\n  children:\n    - id: third\n      kind: button\n      text: Third\n    - id: first\n      kind: button\n      text: First # keep this note\n    - id: second\n      kind: button\n      text: Second\n`;
 expect(saved.changed).toBe(true);
 expect(new TextDecoder().decode(required(await repository.read(saved.revision,'home.yaml',10000)))).toBe(expected);
 expect(required(await repository.read('original','home.yaml',10000))).toEqual(encode(authored));
 database.close();await database.open();expect(required(await activation.recover()).verified).toBe(true);
 expect(required(await activation.current())?.revision).toBe(saved.revision);
 expect(new TextDecoder().decode(required(await repository.read(saved.revision,'home.yaml',10000)))).toBe(expected);
});
it('rejects a conflicting increment and treats an already committed request as an idempotent retry',async()=>{
 const {repository,activation,service}=await fixture();const saved=required(await service.apply(request));
 const conflict=await service.apply({...request,customization:{...request.customization,change:{kind:'increment',step:0.5}}});
 expect(conflict.ok).toBe(false);expect(required(await activation.current())?.revision).toBe(saved.revision);
 expect(required(await repository.read(saved.revision,'home.yaml',10000))).toEqual(encode(source.replace('step: 1 #','step: 0.25 #')));
 const retry=required(await service.apply(request));expect(retry.changed).toBe(false);expect(retry.revision).toBe(saved.revision);expect(retry.base_revision).toBe('original');expect(retry.previous_revision).toBe(saved.revision);
});
it('publishes only one concurrent edit and preserves a recoverable revision on storage failure',async()=>{
 const {database,repository,activation,service}=await fixture();
 const results=await Promise.all([service.apply(request),service.apply({...request,customization:{...request.customization,change:{kind:'increment',step:0.5}}})]);
 expect(results.filter(result=>result.ok)).toHaveLength(1);expect(required(await activation.current())?.generation).toBe(2);
 expect(required(await activation.recover()).verified).toBe(true);
 const active=required(await activation.current())!;
 const failed=new ScreenEditService(repository,activation,{limits:DEFAULT_LIMITS,available_capabilities:[],new_revision:()=> 'quota-failure'});
 const reject_write=()=>{throw new DOMException('Simulated full storage','QuotaExceededError');};
 database.files.hook('creating',reject_write);
 const unavailable=await failed.apply({...request,base_revision:active.revision,customization:{...request.customization,change:{kind:'increment',step:0.75}}});
 database.files.hook('creating').unsubscribe(reject_write);
 expect(unavailable.ok).toBe(false);expect(required(await activation.current())).toEqual(active);expect(required(await activation.recover()).verified).toBe(true);
});
it('keeps the original active if publication is interrupted and refuses temporary-only storage',async()=>{
 const {repository,activation}=await fixture();
 const interrupted=new ScreenEditService(repository,{current:()=>activation.current(),publish:async()=>({ok:false,error:{code:'injected_write_failure',message:'Simulated interruption before publication',retryable:true}})},{limits:DEFAULT_LIMITS,available_capabilities:[],new_revision:()=>`interrupted-${crypto.randomUUID()}`});
 expect((await interrupted.apply(request)).ok).toBe(false);expect(required(await activation.current())?.revision).toBe('original');
 expect(required(await activation.recover()).verified).toBe(true);
 repository.use_ephemeral();expect((await interrupted.apply(request)).ok).toBe(false);
});
it('keeps the original active when candidate readback fails at the publication boundary',async()=>{
 const {repository,activation,service}=await fixture();
 const read=repository.read.bind(repository);let candidate_reads=0;
 repository.read=async(revision,path,max_bytes)=>{
  if(revision!=='original'&&path==='home.yaml'&&++candidate_reads===3)return {ok:false,error:{code:'injected_read_failure',message:'Candidate readback interrupted',retryable:true}};
  return read(revision,path,max_bytes);
 };
 const result=await service.apply(request);
 repository.read=read;
 expect(result.ok).toBe(false);expect(candidate_reads).toBe(3);
 expect(required(await activation.current())?.revision).toBe('original');
 expect(required(await activation.recover()).verified).toBe(true);
});
