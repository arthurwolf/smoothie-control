import { afterEach, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import { indexedDB, IDBKeyRange } from 'fake-indexeddb';
import Dexie from 'dexie';
import { DEFAULT_LIMITS, type Result } from '@smoothie-control/contracts';
import { create_browser_application } from '../composition/create_browser_application';
import type { BrowserApplication, BrowserApplicationConfig, HostSnapshot } from '../composition/types';
import { BrowserDatabase } from '../storage/browser_database';
import { ContentFiles } from '../content/content_files';
import { file_list_source } from '../content/file_list_source';
import { DEFAULT_PACKAGE_LIMITS, type PackageSource, type PackageReadLimits } from '../content/source';
import { FakeCard } from './support/fake_card';
import { theme, config, required, screen } from '../../../core/src/test/runtime_helpers';

const cleanups:(()=>Promise<unknown>)[]=[];
const dependencies={...Dexie.dependencies};
afterEach(async()=>{for(const cleanup of cleanups.splice(0).reverse())await cleanup();Object.assign(Dexie.dependencies,dependencies);});
/** Isolated interface (metadata-only package.yaml) whose initial button emits the shared host command. */
function source(id:string,family='printer',home_path='home.yaml',required_content?:readonly string[],padding=0):PackageSource{
 const bytes=JSON.stringify(screen('home',[{id:'switch',kind:'button',text:'Switch interface',events:{activate:[{kind:'set_setting',key:'interface.select',value:family}]}}],{initial_focus:'switch'}));
 const manifest={schema_version:'0.1',package_id:id,package_version:'1.0.0',entry_screen:home_path,required_content};
 return required(file_list_source([new File([JSON.stringify(manifest)],'package.yaml'),new File([bytes],home_path),...(padding?[new File([new Uint8Array(padding)],'padding.bin')]:[])],DEFAULT_PACKAGE_LIMITS));
}
/** The interface id remembered in persisted settings (the browser equivalent of the firmware's stored choice). */
async function remembered(database:BrowserDatabase):Promise<string|undefined>{const record=await database.settings.get('appearance.v1');return record?(JSON.parse(record.value) as {selected_interface_id?:string}).selected_interface_id:undefined;}
/** Wait on an application notification, never inspect evolving state in a polling loop. */
function until(app:BrowserApplication,predicate:(snapshot:HostSnapshot)=>boolean):Promise<HostSnapshot>{
 if(predicate(app.get_host_snapshot()))return Promise.resolve(app.get_host_snapshot());
 return new Promise(resolve=>{let unsubscribe:()=>void=()=>undefined;let matched=false;unsubscribe=app.subscribe(snapshot=>{if(predicate(snapshot)){matched=true;unsubscribe();resolve(snapshot);}});if(matched)unsubscribe();});
}
/** Happy DOM owns browser timing; the real runtime, router and package activation remain in use. */
function application(resolve:NonNullable<BrowserApplicationConfig['interface_source']>,capture_database?:(database:BrowserDatabase)=>void,capture_window?:(window:Window)=>void,now_ms:()=>number=()=>Math.floor(performance.now()),database_name?:string,capture_content_files?:(content_files:ContentFiles)=>void,decode_image:BrowserApplicationConfig['decode_image']=async()=>{throw new Error('Images unused');},package_limits:PackageReadLimits=DEFAULT_PACKAGE_LIMITS):BrowserApplication{
 Dexie.dependencies.indexedDB=indexedDB;Dexie.dependencies.IDBKeyRange=IDBKeyRange;
 const window=new Window({url:'https://shared-interface-test.invalid'});
 capture_window?.(window);
 const database=new BrowserDatabase(database_name??`test-shared-interface-${crypto.randomUUID()}`,()=>undefined);
 capture_database?.(database);
 const content_files=new ContentFiles(database,package_limits);
 capture_content_files?.(content_files);
 const document=window.document as unknown as Document;
 const canvas_context={font:'',measureText:(text:string)=>({width:text.length*8,actualBoundingBoxAscent:12})};
 window.HTMLCanvasElement.prototype.getContext=(()=>canvas_context) as unknown as typeof window.HTMLCanvasElement.prototype.getContext;
 const app=required(create_browser_application({window:window as unknown as BrowserApplicationConfig['window'],document,now_ms,crypto,environment:{fetch,create_websocket:()=>{throw new Error('No network');},origin:'https://shared-interface-test.invalid',secure_context:true},database,content_files,limits:DEFAULT_LIMITS,package_limits,
 transport_limits:{max_receive_bytes:65536,max_write_bytes:4096,max_queue_depth:32,connect_timeout_ms:1000,read_timeout_ms:1000,write_timeout_ms:1000,max_receive_work_per_turn:16384},
 plugin_config:{limits:{max_module_bytes:524288,max_memory_pages:32,max_stack_bytes:32768,max_guest_calls:8,max_event_bytes:65536,max_queue_depth:32,max_handles:128,max_asset_bytes:1024,max_scene_nodes:256,execution_timeout_ms:1000},capability_policy:{state:true},engine_options:{allow_untrusted:true,hard_interrupt_available:true}},plugin_worker_url:new URL('https://shared-interface-test.invalid/worker'),initial_theme:theme,viewport:config().viewport,capabilities:{secure_context:true,serial:false,directory_picker:false,indexed_db:true,worker:true,wasm:true,audio:false,gamepad:false,origin:'https://shared-interface-test.invalid'},create_resize_observer:()=>({observe(){},disconnect(){}}),create_audio_context:()=>{throw new Error('Audio forbidden');},decode_image,object_urls:URL,interface_source:resolve}));
 cleanups.push(async()=>{await app.dispose();await database.delete();await window.happyDOM.close();});
 return app;
}
/** Activate the focused shared selector through the public input port. */
function activate(app:BrowserApplication):void{required(app.dispatch_input({kind:'activate',source:'button',timestamp:Math.floor(performance.now()),repeat:false}));}

it('should switch interfaces without retaining the command as a setting',async()=>{
 const app=application(async family=>({ok:true,value:source(`target-${family}`)}));
 required(await app.select_package({kind:'source',source:source('first')}));
 await until(app,s=>s.runtime.lifecycle==='visible');const changed=until(app,s=>s.selected_package_id==='target-printer');activate(app);await changed;
 expect(app.get_host_snapshot().host_preview?.settings.interface).toBeUndefined();
 expect(app.get_host_snapshot().machine).toBeUndefined();
});

it('preserves the visible interface when an incoming shared task lacks its local callback',async()=>{
 let database!:BrowserDatabase;
 const app=application(async()=>({ok:true,value:source('unused')}),value=>{database=value;});
 required(await app.select_package({kind:'source',source:source('callback-retained')}));
 const before=await until(app,s=>s.runtime.lifecycle==='visible');
 const result=await app.select_package({kind:'source',source:source(
  'callback-missing','cnc','home.yaml',['job-review.yaml']
 )});
 expect(result).toMatchObject({ok:false,error:{code:'missing_file',message:expect.stringContaining('job-review.yaml')}});
 const after=app.get_host_snapshot();
 expect(after.runtime.interface_id).toBe(before.runtime.interface_id);
 expect(after.runtime.screen_path).toBe(before.runtime.screen_path);
 expect(await remembered(database)).toBe(before.selected_interface_id);
 expect(await database.content_files.where('interface_id').equals('browser:callback-missing').count()).toBe(0);
});

it('should retain the active interface when a family is unknown, its resolver rejects or admission fails',async()=>{
 let mode:'unknown'|'throw'|'bad'='unknown';
 const app=application(async()=>({ok:false,error:{code:'unused',message:'Unused resolver',retryable:false}}));
 const resolver_error = async () => {
  if(mode==='throw')throw new Error('Resolver failed');
  if(mode==='bad')return {ok:true as const,value:{label:'bad',inventory:'complete' as const,paths:async()=>({ok:true as const,value:[]}),read:async()=>({ok:false as const,error:{code:'missing',message:'missing',retryable:false}}),dispose(){}}};
  return {ok:false as const,error:{code:'unknown_interface',message:'Unknown family',retryable:false}};
 };
 required(await app.select_package({kind:'source',source:{...source('retained'),interface_id:'builtin:printer'}}));
 await until(app,s=>s.runtime.lifecycle==='visible');
 required(app.set_interface_catalogue([{schema_version:'0.1',id:'printer',title:'Printer',description:'Printer fixture'}],resolver_error));
 const revision=app.get_host_snapshot().selected_interface_id;
 const selection_error=(snapshot:HostSnapshot):string|undefined=>{
  const catalogue=snapshot.host_preview?.settings.interfaces;
  return catalogue && typeof catalogue==='object' && 'error' in catalogue && typeof catalogue.error==='string' ? catalogue.error : undefined;
 };
 for(const next of ['unknown','throw','bad'] as const){
  mode=next;
  const previous=selection_error(app.get_host_snapshot());
  const failed=until(app,s=>{const message=selection_error(s);return message!==undefined&&message!==previous;});
  activate(app);
  const result=await failed;
  expect(result.selected_interface_id).toBe(revision);
  expect(result.host_preview?.settings.interfaces).toMatchObject({active:'printer',error:expect.any(String)});
 }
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


it('should retain the visible interface and its stored files when storing the candidate fails',async()=>{
 let database!:BrowserDatabase;
 const app=application(async()=>({ok:true,value:source('publication-candidate')}),value=>{database=value;});
 required(await app.select_package({kind:'source',source:source('publication-retained')}));
 await until(app,s=>s.runtime.lifecycle==='visible');
 const selected=app.get_host_snapshot().selected_interface_id;expect(selected).toBe('browser:publication-retained');
 const original=database.content_files.bulkPut.bind(database.content_files);
 database.content_files.bulkPut=(()=>{throw new Error('Injected storage failure');}) as unknown as typeof database.content_files.bulkPut;
 const count=app.get_host_snapshot().diagnostics.length;const failed=until(app,s=>s.diagnostics.length>count);activate(app);await failed;
 database.content_files.bulkPut=original;
 expect(app.get_host_snapshot().selected_interface_id).toBe(selected);
 expect(app.get_host_snapshot().runtime.interface_id).toBe(selected);
 expect(await database.content_files.where('interface_id').equals('browser:publication-candidate').count()).toBe(0);
 expect(await database.content_files.get([selected!,'home.yaml'])).toBeDefined();
 expect(await remembered(database)).toBe(selected);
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
 const revision=app.get_host_snapshot().selected_interface_id;
 timeouts.length=0;activate(app);await next_started;
 expect(timeouts).toHaveLength(1);
 timeouts[0]!();
 expect(app.get_host_snapshot().error?.code).toBe('interface_source_timeout');
 expect(app.get_host_snapshot().selected_interface_id).toBe(revision);
 next_started=new Promise<void>(resolve=>{started=resolve;});activate(app);await next_started;
 let late_disposals=0;const late=source('retired-late');
 resolvers[0]!({ok:true,value:{...late,dispose(){late_disposals++;late.dispose();}}});
 await Promise.resolve();await Promise.resolve();
 expect(late_disposals).toBe(1);
 expect(app.get_host_snapshot().selected_interface_id).toBe(revision);
 expect((await remembered(database))).toBe(revision);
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

it('should bound aggregate import, preserve the remembered selection and ignore a late timed-out read',async()=>{
 let now=1000;let window!:Window;let database!:BrowserDatabase;let release!:()=>void;let started!:()=>void;
 const blocked=new Promise<void>(resolve=>{release=resolve;});const reading=new Promise<void>(resolve=>{started=resolve;});
 const app=application(async()=>({ok:false,error:{code:'unused',message:'unused',retryable:false}}),value=>{database=value;},value=>{window=value;},()=>now);
 required(await app.select_package({kind:'source',source:source('deadline-old')}));await until(app,s=>s.runtime.lifecycle==='visible');const revision=app.get_host_snapshot().selected_interface_id;
 const candidate=source('deadline-late');
 const pending=app.select_package({kind:'source',source:{...candidate,async read(path,max_bytes,signal){if(path==='home.yaml'){started();await blocked;}return candidate.read(path,max_bytes,signal);}}});
 await reading;now+=120000;window.document.dispatchEvent(new window.Event('visibilitychange'));
 const result=await pending;expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe('timeout');
 expect(app.get_host_snapshot().selected_interface_id).toBe(revision);expect((await remembered(database))).toBe(revision);
 required(await app.select_package({kind:'source',source:source('deadline-new')}));await until(app,s=>s.selected_package_id==='deadline-new');
 release();await new Promise<void>(resolve=>window.setTimeout(resolve,0));
 expect(app.get_host_snapshot().selected_package_id).toBe('deadline-new');expect((await remembered(database))).toBe(app.get_host_snapshot().selected_interface_id);
});

it('should publish SD metadata and switch an arbitrary installed interface to its package home',async()=>{
 let database!:BrowserDatabase;
 const app=application(async()=>({ok:false,error:{code:'unused',message:'unused',retryable:false}}),value=>{database=value;});
 required(await app.select_package({kind:'source',source:source('sd-current','workshop')}));await until(app,s=>s.runtime.lifecycle==='visible');
 required(app.set_interface_catalogue([{schema_version:'0.1',id:'workshop',title:'Workshop',description:'Custom installed panel'}],async id=>({ok:true,value:source(`custom-${id}`)})));
 expect(app.get_host_snapshot().host_preview?.settings.interfaces).toEqual({count:1,entries:{'0':{id:'workshop',title:'Workshop',description:'Custom installed panel'}}});
 const switched=until(app,s=>s.selected_package_id==='custom-workshop'&&!s.saving);activate(app);await switched;
 expect((await remembered(database))).toBe(app.get_host_snapshot().selected_interface_id);
 expect(app.get_host_snapshot().runtime.screen_path).toBe('home.yaml');
 expect(app.set_interface_catalogue([{schema_version:'0.1',id:'../bad',title:'Bad',description:'Unsafe'}],async()=>({ok:true,value:source('bad')})).ok).toBe(false);
});

it('should restore the successful interface selection after disposing and reopening the browser application',async()=>{
 const name=`test-interface-restart-${crypto.randomUUID()}`;
 const resolver=async()=>({ok:true as const,value:source('restart-selected')});
 const first=application(resolver,undefined,undefined,undefined,name);
 required(await first.select_package({kind:'source',source:source('restart-original')}));await until(first,s=>s.runtime.lifecycle==='visible');
 const changed=until(first,s=>s.selected_package_id==='restart-selected');activate(first);await changed;const revision=first.get_host_snapshot().selected_interface_id!;
 await first.dispose();
 const reopened=application(resolver,undefined,undefined,undefined,name);required(await reopened.recover_storage());
 expect(reopened.get_host_snapshot().selected_interface_id).toBe(revision);
 expect(reopened.get_host_snapshot().runtime.lifecycle).toBe('visible');
 expect(reopened.get_host_snapshot().selected_package_id).toBe('restart-selected');expect(reopened.get_host_snapshot().runtime.screen_path).toBe('home.yaml');
});

it('should store a built-in family under its builtin id and reopen it after restart',async()=>{
 const name=`test-interface-builtin-${crypto.randomUUID()}`;let database!:BrowserDatabase;
 const first=application(async()=>({ok:true,value:source('unused')}),value=>{database=value;},undefined,undefined,name);
 required(await first.select_package({kind:'source',source:{...source('builtin-family','cnc'),interface_id:'builtin:cnc'}}));
 expect(first.get_host_snapshot().selected_interface_id).toBe('builtin:cnc');expect(first.get_host_snapshot().runtime.interface_id).toBe('builtin:cnc');
 expect(await database.content_files.get(['builtin:cnc','home.yaml'])).toBeDefined();
 await until(first,s=>!s.saving);expect(await remembered(database)).toBe('builtin:cnc');
 await first.dispose();
 const reopened=application(async()=>({ok:true,value:source('unused')}),undefined,undefined,undefined,name);required(await reopened.recover_storage());
 expect(reopened.get_host_snapshot().selected_interface_id).toBe('builtin:cnc');expect(reopened.get_host_snapshot().runtime.lifecycle).toBe('visible');
 expect(reopened.get_host_snapshot().runtime.screen_path).toBe('home.yaml');
 await reopened.dispose();
});

it('should ignore a legacy files list in package.yaml, including stale digests',async()=>{
 const home=new TextEncoder().encode(JSON.stringify(screen('home',[{id:'legacy',kind:'button',text:'Legacy'}],{initial_focus:'legacy'})));
 const manifest={schema_version:'0.1',package_id:'legacy-files',package_version:'1',entry_screen:'home.yaml',files:[{path:'home.yaml',byte_length:1,sha256:'0'.repeat(64),media_type:'application/yaml'}]};
 const legacy=required(file_list_source([new File([JSON.stringify(manifest)],'package.yaml'),new File([home],'home.yaml')],DEFAULT_PACKAGE_LIMITS));
 const app=application(async()=>({ok:true,value:source('unused')}));
 required(await app.select_package({kind:'source',source:legacy}));
 expect(app.get_host_snapshot().selected_interface_id).toBe('browser:legacy-files');expect(app.get_host_snapshot().runtime.lifecycle).toBe('visible');
 await app.dispose();
});

it('should acknowledge successful selection only after a distinct candidate home is visible',async()=>{
 const app=application(async()=>({ok:true,value:source('unused')}));
 required(await app.select_package({kind:'source',source:source('before-visible')}));
 required(await app.select_package({kind:'source',source:source('after-visible','printer','custom-start.yaml')}));
 const snapshot=app.get_host_snapshot();expect(snapshot.selected_package_id).toBe('after-visible');expect(snapshot.runtime.interface_id).toBe(snapshot.selected_interface_id);expect(snapshot.runtime.screen_path).toBe('custom-start.yaml');expect(snapshot.runtime.lifecycle).toBe('visible');
});
it('should offer, not start, the remembered interface when storage is reopened without restore_selection (page reload)',async()=>{
 const name=`test-interface-reload-${crypto.randomUUID()}`;
 const resolver=async()=>({ok:true as const,value:source('reload-selected')});
 const first=application(resolver,undefined,undefined,undefined,name);
 required(await first.select_package({kind:'source',source:source('reload-original')}));await until(first,s=>s.runtime.lifecycle==='visible');
 const changed=until(first,s=>s.selected_package_id==='reload-selected');activate(first);await changed;const revision=first.get_host_snapshot().selected_interface_id!;
 await first.dispose();
 const reopened=application(resolver,undefined,undefined,undefined,name);required(await reopened.recover_storage({restore_selection:false}));
 expect(reopened.get_host_snapshot().selected_interface_id).toBeUndefined();
 expect(reopened.get_host_snapshot().stored_interface_id).toBe(revision);
 required(await reopened.select_package({kind:'stored',interface_id:revision}));await until(reopened,s=>s.runtime.lifecycle==='visible');
 expect(reopened.get_host_snapshot().selected_package_id).toBe('reload-selected');
});
it('should restore the previous selection and home when the stored candidate home fails to load',async()=>{
 let content_files!:ContentFiles;let database!:BrowserDatabase;
 const app=application(async()=>({ok:true,value:source('unused')}),value=>{database=value;},undefined,undefined,undefined,value=>{content_files=value;});
 required(await app.select_package({kind:'source',source:source('load-retained')}));const selected=app.get_host_snapshot().selected_interface_id!;
 const read=content_files.read.bind(content_files);let failed=false;
 content_files.read=async(interface_id,path,max,signal)=>{if(!failed&&interface_id!==selected&&path==='home.yaml'){failed=true;return {ok:false,error:{code:'injected_home_failure',message:'Candidate home load failed after storage',retryable:false}};}return read(interface_id,path,max,signal);};
 const result=await app.select_package({kind:'source',source:source('load-failed')});expect(result.ok).toBe(false);expect(failed).toBe(true);
 expect(await remembered(database)).toBe(selected);expect(app.get_host_snapshot().selected_interface_id).toBe(selected);expect(app.get_host_snapshot().runtime.interface_id).toBe(selected);expect(app.get_host_snapshot().runtime.screen_path).toBe('home.yaml');expect(app.get_host_snapshot().runtime.lifecycle).toBe('visible');
});

it('should retain the old selection and home when a candidate image cannot decode',async()=>{
 let database!:BrowserDatabase;const app=application(async()=>({ok:true,value:source('unused')}),value=>{database=value;});
 required(await app.select_package({kind:'source',source:source('image-retained')}));const revision=app.get_host_snapshot().selected_interface_id!;
 const image=new Uint8Array(24);const view=new DataView(image.buffer);view.setUint32(0,0x89504e47);view.setUint32(16,1);view.setUint32(20,1);
 const home=new TextEncoder().encode(JSON.stringify(screen('candidate-image',[{kind:'image',id:'candidate',asset:'candidate.png'}])));
 const manifest={schema_version:'0.1',package_id:'image-candidate',package_version:'1',entry_screen:'home.yaml'};
 const candidate=required(file_list_source([new File([JSON.stringify(manifest)],'package.yaml'),new File([home],'home.yaml'),new File([image],'candidate.png')],DEFAULT_PACKAGE_LIMITS));
 expect((await app.select_package({kind:'source',source:candidate})).ok).toBe(false);
 expect((await remembered(database))).toBe(revision);expect(app.get_host_snapshot().selected_interface_id).toBe(revision);expect(app.get_host_snapshot().runtime.interface_id).toBe(revision);expect(app.get_host_snapshot().runtime.lifecycle).toBe('visible');
});

it('should activate preloaded images when selecting another interface',async()=>{
 let window!:Window;let decodes=0;
 const app=application(async()=>({ok:true,value:source('unused')}),undefined,value=>{window=value;},undefined,undefined,undefined,
  async()=>{decodes++;return {width:13,height:7,close(){}} as ImageBitmap;});
 const surface=window.document.createElement('div');window.document.body.append(surface);required(app.mount(surface as unknown as HTMLElement));
 required(await app.select_package({kind:'source',source:source('image-old')}));
 const image=new Uint8Array(24);const view=new DataView(image.buffer);view.setUint32(0,0x89504e47);view.setUint32(16,13);view.setUint32(20,7);
 const home=new TextEncoder().encode(JSON.stringify(screen('image-home',[{kind:'image',id:'candidate',asset:'candidate.png'}])));
 const manifest={schema_version:'0.1',package_id:'image-next',package_version:'1',entry_screen:'home.yaml'};
 const candidate=required(file_list_source([new File([JSON.stringify(manifest)],'package.yaml'),new File([home],'home.yaml'),new File([image],'candidate.png')],DEFAULT_PACKAGE_LIMITS));
 required(await app.select_package({kind:'source',source:candidate}));await until(app,s=>s.runtime.lifecycle==='visible'&&s.selected_package_id==='image-next');
 expect(decodes).toBe(1);expect(surface.querySelector('[data-node-id="candidate"]')).not.toBeNull();
});

it('should update the visible interface when its image finishes during a switch',async()=>{
 let window!:Window;let files!:ContentFiles;let decodes=0;let release_image!:()=>void;let image_started!:()=>void;
 const image_wait=new Promise<void>(resolve=>{release_image=resolve;});const image_ready=new Promise<void>(resolve=>{image_started=resolve;});
 const app=application(async()=>({ok:true,value:source('unused')}),undefined,value=>{window=value;},undefined,undefined,value=>{files=value;},
  async()=>{decodes++;if(decodes===2){image_started();await image_wait;return {width:23,height:9,close(){}} as ImageBitmap;}return {width:13,height:7,close(){}} as ImageBitmap;});
 const surface=window.document.createElement('div');window.document.body.append(surface);required(app.mount(surface as unknown as HTMLElement,{width:320,height:240,shape:'rect'}));
 const image=new Uint8Array(24);const view=new DataView(image.buffer);view.setUint32(0,0x89504e47);view.setUint32(16,13);view.setUint32(20,7);
 const home=new TextEncoder().encode(JSON.stringify(screen('late-image',[{kind:'image',id:'late',asset:'late.png'}])));
 const manifest={schema_version:'0.1',package_id:'image-visible',package_version:'1',entry_screen:'home.yaml'};
 const initial=required(file_list_source([new File([JSON.stringify(manifest)],'package.yaml'),new File([home],'home.yaml'),new File([image],'late.png')],DEFAULT_PACKAGE_LIMITS));
 required(await app.select_package({kind:'source',source:initial}));const old=app.get_host_snapshot().selected_interface_id!;
 view.setUint32(16,23);view.setUint32(20,9);required(await files.write(old,'late.png',image));
 required(await app.update_settings(app.get_host_snapshot().settings,{...theme,colors:{...theme.colors,background:'#123456'}}));await image_ready;
 let release_home!:()=>void;let home_started!:()=>void;const home_wait=new Promise<void>(resolve=>{release_home=resolve;});const home_ready=new Promise<void>(resolve=>{home_started=resolve;});
 const read=files.read.bind(files);files.read=async(id,path,max,signal)=>{if(id!==old&&path==='home.yaml'){home_started();await home_wait;}return read(id,path,max,signal);};
 const switching=app.select_package({kind:'source',source:source('late-next')});await home_ready;
 const before=app.get_host_snapshot().runtime.revision;const updated=until(app,s=>s.runtime.interface_id===old&&s.runtime.revision>before);
 release_image();await updated;expect((surface.querySelector('[data-node-id="late"]') as HTMLElement | null)?.style.height).toBe('9px');
 release_home();required(await switching);expect(app.get_host_snapshot().selected_package_id).toBe('late-next');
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

it('should write a stored edit of an SD interface back to its card with a pack for the previewed board',async()=>{
 let content_files!:ContentFiles;
 const app=application(async()=>({ok:true,value:source('unused')}),undefined,undefined,undefined,undefined,value=>{content_files=value;});
 const card=new FakeCard();
 card.add('data/screens/src/cnc/home.yaml',new TextEncoder().encode('installed'));
 const base=source('card-edit');
 required(await app.select_package({kind:'source',source:{...base,interface_id:'sd:cnc',card:card.handle()}}));
 await until(app,s=>s.runtime.lifecycle==='visible');
 const edited=new TextEncoder().encode(JSON.stringify(screen('home',[{id:'label',kind:'text',text:'Edited on the card'}])));
 required(await content_files.update('sd:cnc','home.yaml',()=>({ok:true,value:edited})));
 expect(card.files.get('data/screens/src/cnc/home.yaml')).toEqual(edited);
 const packs=[...card.files.keys()].filter(path=>path.endsWith('.scpk'));
 expect(packs).toHaveLength(1);
 expect(packs[0]).toMatch(/^data\/screens\/compiled\/(rect-\d+x\d+|round-\d+)\/cnc\/home\.scpk$/u);
 expect(Buffer.from(card.files.get(packs[0]!)!).includes('Edited on the card')).toBe(true);
});

it('should read required remote content once and reuse it for a stored selection', async () => {
 const base = source('read-once', 'printer', 'home.yaml', ['home.yaml']);
 const calls: string[] = [];
 const partial: PackageSource = {
  ...base, inventory: 'partial',
  paths: async () => ({ ok: true, value: ['package.yaml'] }),
  read: async (path, limit, signal) => {
   calls.push(path);
   return base.read(path, limit, signal);
  },
 };
 const app = application(async () => ({ ok: true, value: source('unused') }));
 required(await app.select_package({ kind: 'source', source: partial }));
 await until(app, state => state.runtime.lifecycle === 'visible');
 const interface_id = app.get_host_snapshot().selected_interface_id!;
 expect(calls).toEqual(['package.yaml', 'home.yaml']);
 required(await app.select_package({ kind: 'stored', interface_id }));
 expect(calls).toEqual(['package.yaml', 'home.yaml']);
});

// The small fixture preserves the same aggregate-vs-package bound as the public preview.
it('retains ordinary temporary imports but an opt-in disposable catalogue switches indefinitely within the unchanged cap',async()=>{
 const limits={...DEFAULT_PACKAGE_LIMITS,max_package_bytes:3000};
 const create=()=>{let files!:ContentFiles;const app=application(async()=>({ok:true,value:source('unused')}),undefined,undefined,undefined,undefined,v=>{files=v;},undefined,limits);return {app,files};};
 const ordinary=create();required(ordinary.app.use_ephemeral_storage());
 for(const id of ['s1','s2'])required(await ordinary.app.select_package({kind:'source',source:source(id,'printer','home.yaml',undefined,1000)}));
 expect(await ordinary.app.select_package({kind:'source',source:source('s3','printer','home.yaml',undefined,1000)})).toMatchObject({ok:false,error:{code:'memory_limit'}});
 expect(required(await ordinary.files.paths('browser:s1'))).toContain('padding.bin');
 const active=create();required(active.app.use_ephemeral_storage({retain_only_active:true}));
 for(const id of ['s1','s2','s3','s4','s5','s6','s1','s6']){
  const prior=active.app.get_host_snapshot().selected_interface_id;
  required(await active.app.select_package({kind:'source',source:source(id,'printer','home.yaml',undefined,1000)}));
  const selected=active.app.get_host_snapshot();expect(selected.selected_interface_id).toBe('browser:'+id);expect(selected.runtime.interface_id).toBe('browser:'+id);expect(selected.runtime.lifecycle).toBe('visible');
  expect(required(await active.files.paths('browser:'+id))).toContain('padding.bin');
  if(prior&&prior!==selected.selected_interface_id)expect(required(await active.files.paths(prior))).toEqual([]);
 }
 // A legitimate candidate-plus-active overflow still fails; it must not release the active package before rollback.
 const before=active.app.get_host_snapshot().selected_interface_id!;
 expect(await active.app.select_package({kind:'source',source:source('oversized-pair','printer','home.yaml',undefined,2000)})).toMatchObject({ok:false,error:{code:'memory_limit'}});
 expect(active.app.get_host_snapshot().selected_interface_id).toBe(before);
 expect(required(await active.files.paths(before))).toContain('padding.bin');
 expect(required(await active.files.paths('browser:oversized-pair'))).toEqual([]);
});
it('retains the previous visible temporary package after failed activation and drops the rejected candidate',async()=>{
 let files!:ContentFiles;const app=application(async()=>({ok:true,value:source('unused')}),undefined,undefined,undefined,undefined,v=>{files=v;});
 required(app.use_ephemeral_storage({retain_only_active:true}));
 required(await app.select_package({kind:'source',source:source('retained')}));
 const selected=app.get_host_snapshot().selected_interface_id!;
 const read=files.read.bind(files);let injected=false;
 files.read=async(id,path,max,signal)=>{
  if(!injected&&id==='browser:failed'&&path==='home.yaml'){injected=true;return {ok:false,error:{code:'fixture_home_failure',message:'Candidate failed after admission',retryable:false}};}
  return read(id,path,max,signal);
 };
 expect((await app.select_package({kind:'source',source:source('failed')})).ok).toBe(false);
 expect(injected).toBe(true);
 expect(app.get_host_snapshot().selected_interface_id).toBe(selected);
 expect(app.get_host_snapshot().runtime.interface_id).toBe(selected);
 expect(app.get_host_snapshot().runtime.lifecycle).toBe('visible');
 expect(required(await files.paths(selected))).toContain('home.yaml');
 expect(required(await files.paths('browser:failed'))).toEqual([]);
 required(await app.select_package({kind:'source',source:source('retry')}));
 expect(required(await files.paths(selected))).toEqual([]);
 const partial={...source('partial'),inventory:'partial' as const};
 expect(await app.select_package({kind:'source',source:partial})).toMatchObject({ok:false,error:{code:'temporary_source_unsupported'}});
 expect(app.get_host_snapshot().selected_interface_id).toBe('browser:retry');
 const original=required(await files.read('browser:retry','home.yaml',10000));
 expect(await app.select_package({kind:'source',source:source('retry','laser')})).toMatchObject({ok:false,error:{code:'temporary_reimport_unsupported'}});
 expect(required(await files.read('browser:retry','home.yaml',10000))).toEqual(original);
 required(await app.select_package({kind:'stored',interface_id:'browser:retry'}));
 expect(app.get_host_snapshot().runtime.lifecycle).toBe('visible');
 expect(required(await files.read('browser:retry','home.yaml',10000))).toEqual(original);
});
