import {expect, it} from 'bun:test';
import {selected_files,download_interface_files,resolve_interface_asset} from '../../../../web/src/interface_assets';

it('bounds concurrent downloads and preserves file order',async()=>{
 const entries=Array.from({length:17},(_,index)=>['file'+index,String(index)] as const);
 let active=0,peak=0;
 let release!:()=>void;
 const first=new Promise<void>(resolve=>{release=resolve;});
 const files=await download_interface_files(entries,async url=>{
  peak=Math.max(peak,++active);
  if(url==='7')release();
  await (url==='0'?first:Promise.resolve());
  active--;
  return new Response(url);
 });
 expect(peak).toBe(8);
 expect(files.map(file=>file.name)).toEqual(entries.map(([name])=>name));
 expect(files.map(file=>new TextDecoder().decode(file.content))).toEqual(entries.map(([,url])=>url));
});

it('handles empty downloads and stops starting new files when a request fails',async()=>{
 let calls=0;
 const missing=async ():Promise<Response>=>{calls++;return new Response(null,{status:404});};
 expect(await download_interface_files([],missing)).toEqual([]);
 expect(calls).toBe(0);
 const entries=Array.from({length:10},(_,i)=>['file'+i,'missing'+i] as const);
 await expect(download_interface_files(entries,missing)).rejects.toThrow('404');
 expect(calls).toBe(8);
});

it('resolves a shared logical member independently of the calling family',()=>{
 const shared={'../../examples/shared-screens/device-v1/responsive/wifi.yaml':'/assets/common-wifi.yaml'};
 for(const family of ['printer','cnc','laser']){
  expect(resolve_interface_asset({family,path:'shared/device-v1/responsive/wifi.yaml',local:{},shared})).toEqual({ok:true,value:'/assets/common-wifi.yaml'});
 }
});

it('preserves local members and refuses missing or unsafe shared paths',()=>{
 const local={'../../examples/interface-sets/printer/home.yaml':'/assets/printer-home.yaml'};
 expect(resolve_interface_asset({family:'printer',path:'home.yaml',local,shared:{}})).toEqual({ok:true,value:'/assets/printer-home.yaml'});
 for(const path of ['../cnc/home.yaml','/shared/wifi.yaml','shared/../wifi.yaml','shared/missing.yaml']){
  expect(resolve_interface_asset({family:'printer',path,local,shared:{}}).ok).toBe(false);
 }
});

it('keeps explicit hardware geometry libraries distinct without an implicit fallback',()=>{
 const shared={
  '../../examples/shared-screens/device-v1/round/wifi.yaml':'/assets/round-wifi.yaml',
  '../../examples/shared-screens/device-v1/keypad/wifi.yaml':'/assets/keypad-wifi.yaml',
 };
 expect(resolve_interface_asset({family:'printer',path:'shared/device-v1/round/wifi.yaml',local:{},shared})).toEqual({ok:true,value:'/assets/round-wifi.yaml'});
 expect(resolve_interface_asset({family:'cnc',path:'shared/device-v1/keypad/wifi.yaml',local:{},shared})).toEqual({ok:true,value:'/assets/keypad-wifi.yaml'});
 expect(resolve_interface_asset({family:'laser',path:'shared/device-v1/unknown/wifi.yaml',local:{},shared}).ok).toBe(false);
});

it('downloads a shared URL only once even across batches and keeps independent file reads', async () => {
 const { file_list_source } = await import('../content/file_list_source');
 const { DEFAULT_PACKAGE_LIMITS } = await import('../content/source');
 const entries = Array.from({length: 19}, (_, index) => ['alias' + index + '.png', '/same.png'] as const);
 let calls = 0;
 const files = await download_interface_files(entries, async () => {
  calls++;
  return new Response(new Uint8Array([5, 6, 7]));
 });
 expect(calls).toBe(1);
 expect(files.map(file => file.name)).toEqual(entries.map(([name]) => name));
 const packageSource = file_list_source(files, DEFAULT_PACKAGE_LIMITS);
 if (!packageSource.ok) throw Error(packageSource.error.message);
 const source = packageSource.value;
 try {
  for (const [name] of entries) {
   const read = await source.read(name, 3, new AbortController().signal);
   if (!read.ok) throw Error(read.error.message);
   expect(read.value[0]).toBe(5);
   read.value[0] = 0;
  }
 } finally { source.dispose(); }
});

it('limits built-in machine tasks to declared dependencies and keeps variant and runtime icons', async () => {
 const { bundled_member, referenced_icons } = await import('../../../../web/src/bundled_library');
 const required = new Set(['shared/machine-v1/jobs/file-browser.yaml']);
 for (const path of ['shared/device-v1/responsive/wifi.yaml', 'shared/gestures-v1/context.yaml',
                     'shared/icons/LICENSE.txt', ...required]) expect(bundled_member(path, required)).toBe(true);
 for (const path of ['shared/machine-v1/diagnostics/alarms.yaml', 'shared/device-v10/page.yaml',
                     'shared/source/library.json']) expect(bundled_member(path, required)).toBe(false);
 const icons = referenced_icons(['asset: "shared/icons/demo-1.png"', 'variants: [{asset: shared/icons/demo_2.png}]']);
 for (const name of ['demo-1', 'demo_2', 'home', 'arrow-left', 'player-stop']) expect(icons.has('shared/icons/' + name + '.png')).toBe(true);
 expect(icons.has('shared/icons/unused.png')).toBe(false);
});

it('loads only declared probe pages and icons alongside local screens without extra requests',async()=>{
 const entries=[
  ['shared/machine-v1/probing/review.yaml','invalid:review'],
  ['review.yaml','data:text/plain,local'],
  ['shared/icons/probe.png','invalid:icon'],
 ] as const;
 const files=await selected_files(entries,{
  '../../examples/shared-screens/machine-v1/probing/review.yaml':'Probe ±0.05',
  '../../examples/shared-screens/icons/probe.png':'data:image/png;base64,AQID',
  '../../examples/shared-screens/review.yaml':'wrong alias',
  '../../examples/shared-screens/unused.yaml':'unused',
 });
 expect(files.map(f=>f.name)).toEqual(entries.map(([name])=>name));
 expect(files.slice(0,2).map(f=>new TextDecoder().decode(f.content))).toEqual(['Probe ±0.05','local']);
 expect([...new Uint8Array(files[2]!.content)]).toEqual([1,2,3]);
 await expect(selected_files([entries[2]],{'../../examples/shared-screens/icons/probe.png':'bad'})).rejects.toThrow('Invalid shared icon');
});
