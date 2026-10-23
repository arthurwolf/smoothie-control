import { afterEach, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import { indexedDB, IDBKeyRange } from 'fake-indexeddb';
import Dexie from 'dexie';
import { DEFAULT_LIMITS, type Result } from '@smoothie-control/contracts';
import { create_browser_application } from '../composition/create_browser_application';
import type { BrowserApplication, BrowserApplicationConfig, HostSnapshot } from '../composition/types';
import { BrowserDatabase } from '../storage/browser_database';
import { PackageRepository } from '../content/package_repository';
import { file_list_source } from '../content/file_list_source';
import { DEFAULT_PACKAGE_LIMITS, type PackageSource } from '../content/source';
import { theme, config, required, screen } from '../../../core/src/test/runtime_helpers';

const cleanups:(()=>Promise<unknown>)[]=[];
const dependencies={...Dexie.dependencies};
afterEach(async()=>{for(const cleanup of cleanups.splice(0).reverse())await cleanup();Object.assign(Dexie.dependencies,dependencies);});
/** Isolated package whose initial button emits the shared host command. */
function source(id:string,family='printer',home_path='home.yaml'):PackageSource{
 const bytes=JSON.stringify(screen('home',[{id:'switch',kind:'button',text:'Switch interface',events:{activate:[{kind:'set_setting',key:'interface.select',value:family}]}}],{initial_focus:'switch'}));
 const manifest={schema_version:'0.1',package_id:id,package_version:'1.0.0',entry_screen:home_path,files:[{path:home_path,byte_length:new TextEncoder().encode(bytes).length,sha256:new Bun.CryptoHasher('sha256').update(bytes).digest('hex'),media_type:'application/yaml'}]};
 return required(file_list_source([new File([JSON.stringify(manifest)],'package.yaml'),new File([bytes],home_path)],DEFAULT_PACKAGE_LIMITS));
}
/** Wait on an application notification, never inspect evolving state in a polling loop. */
function until(app:BrowserApplication,predicate:(snapshot:HostSnapshot)=>boolean):Promise<HostSnapshot>{
 if(predicate(app.get_host_snapshot()))return Promise.resolve(app.get_host_snapshot());
 return new Promise(resolve=>{let unsubscribe:()=>void=()=>undefined;let matched=false;unsubscribe=app.subscribe(snapshot=>{if(predicate(snapshot)){matched=true;unsubscribe();resolve(snapshot);}});if(matched)unsubscribe();});
}
/** Happy DOM owns browser timing; the real runtime, router and package activation remain in use. */
function application(resolve:NonNullable<BrowserApplicationConfig['interface_source']>,capture_database?:(database:BrowserDatabase)=>void,capture_window?:(window:Window)=>void,now_ms:()=>number=()=>Math.floor(performance.now()),database_name?:string,capture_repository?:(repository:PackageRepository)=>void):BrowserApplication{
 Dexie.dependencies.indexedDB=indexedDB;Dexie.dependencies.IDBKeyRange=IDBKeyRange;
 const window=new Window({url:'https://shared-interface-test.invalid'});
 capture_window?.(window);
 const database=new BrowserDatabase(database_name??`test-shared-interface-${crypto.randomUUID()}`,()=>undefined);
 capture_database?.(database);
 const repository=new PackageRepository(database,DEFAULT_PACKAGE_LIMITS,crypto);
 capture_repository?.(repository);
 const document=window.document as unknown as Document;
 const canvas_context={font:'',measureText:(text:string)=>({width:text.length*8,actualBoundingBoxAscent:12})};
 window.HTMLCanvasElement.prototype.getContext=(()=>canvas_context) as unknown as typeof window.HTMLCanvasElement.prototype.getContext;
 const app=required(create_browser_application({window:window as unknown as BrowserApplicationConfig['window'],document,now_ms,crypto,environment:{fetch,create_websocket:()=>{throw new Error('No network');},origin:'https://shared-interface-test.invalid',secure_context:true},database,repository,limits:DEFAULT_LIMITS,package_limits:DEFAULT_PACKAGE_LIMITS,
 transport_limits:{max_receive_bytes:65536,max_write_bytes:4096,max_queue_depth:32,connect_timeout_ms:1000,read_timeout_ms:1000,write_timeout_ms:1000,max_receive_work_per_turn:16384},
 plugin_config:{limits:{max_module_bytes:524288,max_memory_pages:32,max_stack_bytes:32768,max_guest_calls:8,max_event_bytes:65536,max_queue_depth:32,max_handles:128,max_asset_bytes:1024,max_scene_nodes:256,execution_timeout_ms:1000},capability_policy:{state:true},engine_options:{allow_untrusted:true,hard_interrupt_available:true}},plugin_worker_url:new URL('https://shared-interface-test.invalid/worker'),initial_theme:theme,viewport:config().viewport,capabilities:{secure_context:true,serial:false,directory_picker:false,indexed_db:true,worker:true,wasm:true,audio:false,gamepad:false,origin:'https://shared-interface-test.invalid'},create_resize_observer:()=>({observe(){},disconnect(){}}),create_audio_context:()=>{throw new Error('Audio forbidden');},decode_image:async()=>{throw new Error('Images unused');},object_urls:URL,interface_source:resolve}));
 cleanups.push(async()=>{await app.dispose();await database.delete();await window.happyDOM.close();});
 return app;
}
/** Activate the focused shared selector through the public input port. */
function activate(app:BrowserApplication):void{required(app.dispatch_input({kind:'activate',source:'button',timestamp:Math.floor(performance.now()),repeat:false}));}

it('should switch through transactional package activation without retaining the command as a setting',async()=>{
 const app=application(async family=>({ok:true,value:source(`target-${family}`)}));
 required(await app.select_package({kind:'source',source:source('first')}));
 await until(app,s=>s.runtime.lifecycle==='visible');const changed=until(app,s=>s.selected_package_id==='target-printer');activate(app);await changed;
 expect(app.get_host_snapshot().host_preview?.settings.interface).toBeUndefined();
 expect(app.get_host_snapshot().machine).toBeUndefined();
});

it('should retain the active interface when a family is unknown, its resolver rejects or admission fails',async()=>{
 let mode:'unknown'|'throw'|'bad'='unknown';
 const app=application(async()=>{if(mode==='throw')throw new Error('Resolver failed');if(mode==='bad')return {ok:true,value:{label:'bad',inventory:'complete',paths:async()=>({ok:true,value:[]}),read:async()=>({ok:false,error:{code:'missing',message:'missing',retryable:false}}),dispose(){}}};return {ok:false,error:{code:'unknown_interface',message:'Unknown family',retryable:false}};});
 required(await app.select_package({kind:'source',source:source('retained')}));await until(app,s=>s.runtime.lifecycle==='visible');const revision=app.get_host_snapshot().selected_revision;
 for(const next of ['unknown','throw','bad'] as const){mode=next;const count=app.get_host_snapshot().diagnostics.length;const failed=until(app,s=>s.diagnostics.length>count);activate(app);await failed;expect(app.get_host_snapshot().selected_revision).toBe(revision);}
});

it('should reject overlapping selection and retire a source resolved after disposal',async()=>{
 let finish!:(result:Result<PackageSource>)=>void;let begun!:()=>void;let disposed=0;
 const started=new Promise<void>(resolve=>{begun=resolve;});
 const app=application(async()=>{begun();return new Promise(resolve=>{finish=resolve;});});
 required(await app.select_package({kind:'source',source:source('retained')}));await until(app,s=>s.runtime.lifecycle==='visible');activate(app);await started;
 const competing=source('competing');expect((await app.select_package({kind:'source',source:competing})).ok).toBe(false);
 await app.dispose();const late=source('late');finish({ok:true,value:{...late,dispose(){disposed++;late.dispose();}}});
 await Promise.resolve();await Promise.resolve();expect(disposed).toBe(1);expect(app.get_host_snapshot().phase).toBe('disposed');
});


it('should retain the visible interface and stored pointer when candidate publication fails',async()=>{
 let database!:BrowserDatabase;
 const app=application(async()=>({ok:true,value:source('publication-candidate')}),value=>{database=value;});
 required(await app.select_package({kind:'source',source:source('publication-retained')}));
 await until(app,s=>s.runtime.lifecycle==='visible');
 const revision=app.get_host_snapshot().selected_revision;
 const original=database.activations.put.bind(database.activations);
 database.activations.put=(()=>{throw new Error('Injected publication failure');}) as typeof database.activations.put;
 const count=app.get_host_snapshot().diagnostics.length;const failed=until(app,s=>s.diagnostics.length>count);activate(app);await failed;
 expect(app.get_host_snapshot().selected_revision).toBe(revision);
 expect(app.get_host_snapshot().runtime.package_revision).toBe(revision);
 expect((await database.activations.get('current'))?.revision).toBe(revision);
 database.activations.put=original;
});


it('should release a timed-out lookup and isolate its late completion from a newer selection',async()=>{
 const resolvers:((result:Result<PackageSource>)=>void)[]=[];
 const timeouts:(()=>void)[]=[];
 let started!:()=>void;
 let next_started=new Promise<void>(resolve=>{started=resolve;});
 let database!:BrowserDatabase;
 const app=application(async()=>{started();return new Promise(resolve=>{resolvers.push(resolve);});},value=>{database=value;},window=>{
  const original=window.setTimeout.bind(window);
  window.setTimeout=((callback:()=>void,delay?:number)=>{
   if(delay===30000)timeouts.push(callback);
   return original(callback,delay);
  }) as typeof window.setTimeout;
 });
 required(await app.select_package({kind:'source',source:source('timeout-retained')}));
 await until(app,s=>s.runtime.lifecycle==='visible');
 const revision=app.get_host_snapshot().selected_revision;
 timeouts.length=0;activate(app);await next_started;
 expect(timeouts).toHaveLength(1);
 timeouts[0]!();
 expect(app.get_host_snapshot().error?.code).toBe('interface_source_timeout');
 expect(app.get_host_snapshot().selected_revision).toBe(revision);
 next_started=new Promise<void>(resolve=>{started=resolve;});activate(app);await next_started;
 let late_disposals=0;const late=source('retired-late');
 resolvers[0]!({ok:true,value:{...late,dispose(){late_disposals++;late.dispose();}}});
 await Promise.resolve();await Promise.resolve();
 expect(late_disposals).toBe(1);
 expect(app.get_host_snapshot().selected_revision).toBe(revision);
 expect((await database.activations.get('current'))?.revision).toBe(revision);
 expect((await app.select_package({kind:'source',source:source('must-remain-busy')})).ok).toBe(false);
 const changed=until(app,s=>s.selected_package_id==='newer-winner');
 resolvers[1]!({ok:true,value:source('newer-winner')});await changed;
 expect(app.get_host_snapshot().selected_package_id).toBe('newer-winner');
});

it('should retire the lookup deadline before asynchronous package admission begins',async()=>{
 let expire!:()=>void;let allow_read!:()=>void;let read_started!:()=>void;
 const blocked=new Promise<void>(resolve=>{allow_read=resolve;});
 const started=new Promise<void>(resolve=>{read_started=resolve;});
 const candidate=source('admitted-after-lookup');
 const app=application(async()=>({ok:true,value:{...candidate,async read(path,max_bytes,signal){read_started();await blocked;return candidate.read(path,max_bytes,signal);}}}),undefined,window=>{
  const original=window.setTimeout.bind(window);
  window.setTimeout=((callback:()=>void,delay?:number)=>{if(delay===30000)expire=callback;return original(callback,delay);}) as typeof window.setTimeout;
 });
 required(await app.select_package({kind:'source',source:source('admission-retained')}));
 await until(app,s=>s.runtime.lifecycle==='visible');activate(app);await started;
 // Even an already-queued stale deadline must not report source timeout during package admission.
 expire();expect(app.get_host_snapshot().error).toBeUndefined();
 expect(app.get_host_snapshot().phase).toBe('importing');
 const changed=until(app,s=>s.selected_package_id==='admitted-after-lookup');allow_read();await changed;
 expect(app.get_host_snapshot().selected_package_id).toBe('admitted-after-lookup');
});


it('should admit a progressing package beyond the individual request deadline',async()=>{
 let now=1000;let window!:Window;let release!:()=>void;let started!:()=>void;
 const blocked=new Promise<void>(resolve=>{release=resolve;});const reading=new Promise<void>(resolve=>{started=resolve;});
 const app=application(async()=>({ok:false,error:{code:'unused',message:'unused',retryable:false}}),undefined,value=>{window=value;},()=>now);
 required(await app.select_package({kind:'source',source:source('admission-old')}));await until(app,s=>s.runtime.lifecycle==='visible');
 const candidate=source('admission-large');
 const pending=app.select_package({kind:'source',source:{...candidate,async read(path,max_bytes,signal){if(path==='home.yaml'){started();await blocked;}return candidate.read(path,max_bytes,signal);}}});
 await reading;now+=31000;window.document.dispatchEvent(new window.Event('visibilitychange'));
 await new Promise<void>(resolve=>window.setTimeout(resolve,0));
 expect(app.get_host_snapshot().error).toBeUndefined();expect(app.get_host_snapshot().phase).toBe('importing');
 release();expect((await pending).ok).toBe(true);await until(app,s=>s.selected_package_id==='admission-large');
 expect(app.get_host_snapshot().selected_package_id).toBe('admission-large');
});

it('should bound aggregate admission, preserve the active pointer and ignore a late timed-out read',async()=>{
 let now=1000;let window!:Window;let database!:BrowserDatabase;let release!:()=>void;let started!:()=>void;
 const blocked=new Promise<void>(resolve=>{release=resolve;});const reading=new Promise<void>(resolve=>{started=resolve;});
 const app=application(async()=>({ok:false,error:{code:'unused',message:'unused',retryable:false}}),value=>{database=value;},value=>{window=value;},()=>now);
 required(await app.select_package({kind:'source',source:source('deadline-old')}));await until(app,s=>s.runtime.lifecycle==='visible');const revision=app.get_host_snapshot().selected_revision;
 const candidate=source('deadline-late');
 const pending=app.select_package({kind:'source',source:{...candidate,async read(path,max_bytes,signal){if(path==='home.yaml'){started();await blocked;}return candidate.read(path,max_bytes,signal);}}});
 await reading;now+=120000;window.document.dispatchEvent(new window.Event('visibilitychange'));
 const result=await pending;expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe('timeout');
 expect(app.get_host_snapshot().selected_revision).toBe(revision);expect((await database.activations.get('current'))?.revision).toBe(revision);
 required(await app.select_package({kind:'source',source:source('deadline-new')}));await until(app,s=>s.selected_package_id==='deadline-new');
 release();await new Promise<void>(resolve=>window.setTimeout(resolve,0));
 expect(app.get_host_snapshot().selected_package_id).toBe('deadline-new');expect((await database.activations.get('current'))?.revision).toBe(app.get_host_snapshot().selected_revision);
});

it('should publish SD metadata and switch an arbitrary installed interface to its package home',async()=>{
 let database!:BrowserDatabase;
 const app=application(async()=>({ok:false,error:{code:'unused',message:'unused',retryable:false}}),value=>{database=value;});
 required(await app.select_package({kind:'source',source:source('sd-current','workshop')}));await until(app,s=>s.runtime.lifecycle==='visible');
 required(app.set_interface_catalogue([{schema_version:'0.1',id:'workshop',title:'Workshop',description:'Custom installed panel'}],async id=>({ok:true,value:source(`custom-${id}`)})));
 expect(app.get_host_snapshot().host_preview?.settings.interfaces).toEqual({count:1,entries:{'0':{id:'workshop',title:'Workshop',description:'Custom installed panel'}}});
 const switched=until(app,s=>s.selected_package_id==='custom-workshop');activate(app);await switched;
 expect((await database.activations.get('current'))?.revision).toBe(app.get_host_snapshot().selected_revision);
 expect(app.get_host_snapshot().runtime.screen_path).toBe('home.yaml');
 expect(app.set_interface_catalogue([{schema_version:'0.1',id:'../bad',title:'Bad',description:'Unsafe'}],async()=>({ok:true,value:source('bad')})).ok).toBe(false);
});

it('should restore the successful interface selection after disposing and reopening the browser application',async()=>{
 const name=`test-interface-restart-${crypto.randomUUID()}`;
 const resolver=async()=>({ok:true as const,value:source('restart-selected')});
 const first=application(resolver,undefined,undefined,undefined,name);
 required(await first.select_package({kind:'source',source:source('restart-original')}));await until(first,s=>s.runtime.lifecycle==='visible');
 const changed=until(first,s=>s.selected_package_id==='restart-selected');activate(first);await changed;const revision=first.get_host_snapshot().selected_revision!;
 await first.dispose();
 const reopened=application(resolver,undefined,undefined,undefined,name);required(await reopened.recover_storage());
 expect(reopened.get_host_snapshot().selected_revision).toBe(revision);
 expect(reopened.get_host_snapshot().runtime.lifecycle).toBe('visible');
 expect(reopened.get_host_snapshot().selected_package_id).toBe('restart-selected');expect(reopened.get_host_snapshot().runtime.screen_path).toBe('home.yaml');
});

it('should acknowledge successful selection only after a distinct candidate home is visible',async()=>{
 const app=application(async()=>({ok:true,value:source('unused')}));
 required(await app.select_package({kind:'source',source:source('before-visible')}));
 required(await app.select_package({kind:'source',source:source('after-visible','printer','custom-start.yaml')}));
 const snapshot=app.get_host_snapshot();expect(snapshot.selected_package_id).toBe('after-visible');expect(snapshot.runtime.package_revision).toBe(snapshot.selected_revision);expect(snapshot.runtime.screen_path).toBe('custom-start.yaml');expect(snapshot.runtime.lifecycle).toBe('visible');
});
it('should restore the previous durable selection and home when loading the published candidate fails',async()=>{
 let repository!:PackageRepository;let database!:BrowserDatabase;
 const app=application(async()=>({ok:true,value:source('unused')}),value=>{database=value;},undefined,undefined,undefined,value=>{repository=value;});
 required(await app.select_package({kind:'source',source:source('load-retained')}));const revision=app.get_host_snapshot().selected_revision!;
 const read=repository.read.bind(repository);let failed=false;
 repository.read=async(candidate,path,max,signal)=>{const pointer=await database.activations.get('current');if(!failed&&candidate!==revision&&pointer?.revision===candidate&&path==='home.yaml'){failed=true;return {ok:false,error:{code:'injected_home_failure',message:'Candidate home load failed after publication',retryable:false}};}return read(candidate,path,max,signal);};
 const result=await app.select_package({kind:'source',source:source('load-failed')});expect(result.ok).toBe(false);expect(failed).toBe(true);
 expect((await database.activations.get('current'))?.revision).toBe(revision);expect(app.get_host_snapshot().selected_revision).toBe(revision);expect(app.get_host_snapshot().runtime.package_revision).toBe(revision);expect(app.get_host_snapshot().runtime.screen_path).toBe('home.yaml');expect(app.get_host_snapshot().runtime.lifecycle).toBe('visible');
});

it('should retain the old selection and home when a candidate image cannot decode',async()=>{
 let database!:BrowserDatabase;const app=application(async()=>({ok:true,value:source('unused')}),value=>{database=value;});
 required(await app.select_package({kind:'source',source:source('image-retained')}));const revision=app.get_host_snapshot().selected_revision!;
 const image=new Uint8Array(24);const view=new DataView(image.buffer);view.setUint32(0,0x89504e47);view.setUint32(16,1);view.setUint32(20,1);
 const home=new TextEncoder().encode(JSON.stringify(screen('candidate-image',[{kind:'image',id:'candidate',asset:'candidate.png'}])));
 const member=(path:string,bytes:Uint8Array,media_type:string)=>({path,byte_length:bytes.length,sha256:new Bun.CryptoHasher('sha256').update(bytes).digest('hex'),media_type});
 const manifest={schema_version:'0.1',package_id:'image-candidate',package_version:'1',entry_screen:'home.yaml',files:[member('home.yaml',home,'application/yaml'),member('candidate.png',image,'image/png')]};
 const candidate=required(file_list_source([new File([JSON.stringify(manifest)],'package.yaml'),new File([home],'home.yaml'),new File([image],'candidate.png')],DEFAULT_PACKAGE_LIMITS));
 expect((await app.select_package({kind:'source',source:candidate})).ok).toBe(false);
 expect((await database.activations.get('current'))?.revision).toBe(revision);expect(app.get_host_snapshot().selected_revision).toBe(revision);expect(app.get_host_snapshot().runtime.package_revision).toBe(revision);expect(app.get_host_snapshot().runtime.lifecycle).toBe('visible');
});

it('publishes only persisted gesture preferences to live controls and isolates schemes',async()=>{
 const app=application(async()=>({ok:true,value:source('unused')}));
 const preferences=required(await app.read_gesture_settings('two_button'));
 expect(app.get_host_snapshot().gesture_preferences?.two_button).toEqual(preferences);
 const notifications:HostSnapshot[]=[];const unsubscribe=app.subscribe(snapshot=>notifications.push(snapshot));
 const changed={...preferences,long_ms:900};required(await app.save_gesture_settings('two_button',changed));
 expect(notifications.at(-1)?.gesture_preferences?.two_button?.long_ms).toBe(900);
 expect(app.get_host_snapshot().gesture_preferences?.encoder).toBeUndefined();
 expect((await app.save_gesture_settings('two_button',{...changed,long_ms:0})).ok).toBe(false);
 expect(app.get_host_snapshot().gesture_preferences?.two_button?.long_ms).toBe(900);
 unsubscribe();await app.dispose();
 expect((await app.read_gesture_settings('two_button')).ok).toBe(false);
 expect((await app.save_gesture_settings('two_button',changed)).ok).toBe(false);
});
