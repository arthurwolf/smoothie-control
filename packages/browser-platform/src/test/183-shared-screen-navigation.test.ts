import { expect, it } from 'bun:test';
import { decode_manifest, decode_theme } from '@smoothie-control/core';
import { DEFAULT_LIMITS, type CoreEffect, type CoreEvent, type RenderFrame } from '@smoothie-control/contracts';
import { Driver, required } from '../../../core/src/test/runtime_helpers';
import { HostPreview } from '../composition/host_preview';

const root=new URL('../../../../examples/',import.meta.url);
const wifi='shared/device-v1/responsive/wifi.yaml';
const networks='shared/device-v1/responsive/wifi-networks.yaml';
/** Inventory only manifest members; shared references resolve to the one SD-root tree. */
async function inventory(family:string):Promise<Map<string,Uint8Array>>{
 const prefix=`interface-sets/${family}/`;
 const manifest=required(decode_manifest(new Uint8Array(await Bun.file(new URL(`${prefix}package.yaml`,root)).arrayBuffer()),DEFAULT_LIMITS));
 const files=new Map<string,Uint8Array>();
 for(const member of manifest.files){
  const location=member.path.startsWith('shared/')?member.path.replace(/^shared\//,'shared-screens/'):prefix+member.path;
  const bytes=new Uint8Array(await Bun.file(new URL(location,root)).arrayBuffer());
  expect(bytes.length).toBe(member.byte_length);
  expect(new Bun.CryptoHasher('sha256').update(bytes).digest('hex')).toBe(member.sha256);
  files.set(member.path,bytes);
 }
 return files;
}

for(const family of ['printer','cnc'])it(`should return from shared Wi-Fi scanning to the ${family} caller with inherited theme and no machine requests`,async()=>{
 const files=await inventory(family);
 const theme=required(decode_theme(files.get('theme.yaml')!,DEFAULT_LIMITS));
 const driver=new Driver({theme});
 let last_frame:RenderFrame|undefined;
 const host_events:CoreEvent[]=[];
 const timers=new Map<number,()=>void>();let next_timer=0;
 const host=new HostPreview({now_ms:()=>driver.now,set_timeout:callback=>{timers.set(++next_timer,callback);return next_timer;},clear_timeout:handle=>{timers.delete(handle as number);},emit:(root,value,rejected)=>host_events.push({kind:'host_root_changed',root,value,...(rejected?{rejected}:{}),now_ms:driver.now+1})});
 /** Serve actual declared bytes and route only host setting effects, recording all rendered frames. */
 function settle(initial:readonly CoreEffect[]):void{
  const pending=[...initial];
  while(pending.length||host_events.length){
   const effect=pending.shift();
   if(!effect){const event=host_events.shift()!;const {now_ms:_,...without_clock}=event;pending.push(...driver.send(without_clock));continue;}
   expect(effect.kind).not.toBe('machine_request');
   if(effect.kind==='render'){last_frame=effect.frame;expect(effect.frame.theme_tokens).toEqual(theme);}
   if(effect.kind==='setting_write')host.write_setting(effect.key,effect.value);
   if(effect.kind==='read_content'){
    const bytes=files.get(effect.path);expect(bytes).toBeDefined();
    pending.push(...driver.send({kind:'content_loaded',key:effect.key,path:effect.path,bytes:bytes!}));
   }
  }
 }
 /** Focus controls through the public encoder/button input, preserving generated IDs. */
 function activate(label:string):void{
  for(let step=0;step<100;step++){
   const node=last_frame?.nodes.find(item=>item.id===last_frame?.focus_id);
   if(node&&(node.text===label||node.a11y.label===label||node.id===label)){
    settle(driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}}));return;
   }
   settle(driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+1,repeat:false}}));
  }
  throw new Error(`No focusable ${label} in ${driver.runtime.get_snapshot().screen_path}`);
 }
 host.start();
 settle(driver.send({kind:'start',package_revision:`shared-${family}`,entry_screen:'settings.yaml'}));
 expect(driver.runtime.get_snapshot().screen_path).toBe('settings.yaml');
 activate('Wi-Fi setup');
 expect(driver.runtime.get_snapshot().screen_path).toBe(wifi);
 expect(driver.runtime.get_snapshot().stack_depth).toBe(2);
 activate('wifi_scan');
 expect(driver.runtime.get_snapshot().screen_path).toBe(networks);
 expect(driver.runtime.get_snapshot().stack_depth).toBe(3);
 // The host's deterministic scan completes without any radio, machine or HTTP access.
 for(const callback of [...timers.values()])callback();timers.clear();settle([]);
 expect(last_frame?.nodes.some(node=>node.id==='network_slot_0'&&node.interaction.enabled)).toBe(true);
 activate('shared_back');
 expect(driver.runtime.get_snapshot().screen_path).toBe(wifi);
 expect(driver.runtime.get_snapshot().stack_depth).toBe(2);
 activate('shared_back');
 expect(driver.runtime.get_snapshot().screen_path).toBe('settings.yaml');
 expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
 host.dispose();driver.runtime.dispose();
});

it('should declare byte-identical Wi-Fi screens in both machine packages without local copies',async()=>{
 const printer=await inventory('printer'),cnc=await inventory('cnc');
 for(const path of [wifi,networks]){
  expect(printer.get(path)).toEqual(cnc.get(path));
  expect(await Bun.file(new URL(`interface-sets/printer/${path}`,root)).exists()).toBe(false);
  expect(await Bun.file(new URL(`interface-sets/cnc/${path}`,root)).exists()).toBe(false);
 }
});
