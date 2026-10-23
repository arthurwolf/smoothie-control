import {expect,it} from 'bun:test';
import {discover_sd_interfaces} from '../content/interface_catalogue';
import type {DirectoryHandle,FileHandle} from '../content/directory_source';
/** In-memory directory grants exercise discovery without filesystem or real SD writes. */
function directory(name:string,children:Record<string,DirectoryHandle|FileHandle>):DirectoryHandle{if(name==='sd')children.shared=directory('shared',{'device-v1':directory('device-v1',{responsive:directory('responsive',{'interfaces.yaml':file(JSON.stringify({schema_version:'0.1',id:'home',root:{kind:'button',id:'title',text:'Home',events:{activate:[{kind:'navigate',target:'settings.yaml',mode:'push'}]}}}))})})});return {kind:'directory',name,async *entries(){for(const entry of Object.entries(children))yield entry;},async getDirectoryHandle(key){const child=children[key];if(!child||child.kind!=='directory')throw new Error('Missing directory');return child;},async getFileHandle(key){const child=children[key];if(!child||child.kind!=='file')throw new Error('Missing file');return child;}};}
const file=(text:string):FileHandle=>({kind:'file',getFile:async()=>new File([text],'fixture')});
/** `wide` adds a 480x320 candidate of settings.yaml (its JSON text), declared in the manifest `screens`. */
function installation(id:string,change:(value:Record<string,unknown>)=>void=()=>undefined,wide?:string):DirectoryHandle{
 const metadata:Record<string,unknown>={schema_version:'0.1',id,title:'Custom workshop',description:'Installed independently of built-in families.'};change(metadata);
 const text=JSON.stringify(metadata);const home=JSON.stringify({schema_version:'0.1',id:'home',root:{kind:'button',id:'title',text:'Home',events:{activate:[{kind:'navigate',target:'settings.yaml',mode:'push'}]}}});
 const member=(path:string,data:string)=>({path,byte_length:new TextEncoder().encode(data).length,sha256:new Bun.CryptoHasher('sha256').update(data).digest('hex'),media_type:'application/yaml'});
 const settings=JSON.stringify({schema_version:'0.1',id:'settings',root:{kind:'button',id:'switch',events:{activate:[{kind:'navigate',target:'shared/device-v1/responsive/interfaces.yaml',mode:'push'}]}}});
 const manifest={schema_version:'0.1',package_id:'custom.vendor.package',package_version:'1',entry_screen:'home.yaml',files:[member('interface.yaml',text),member('home.yaml',home),member('settings.yaml',settings),member('shared/device-v1/responsive/interfaces.yaml',home),...(wide===undefined?[]:[member('settings.rect-480x320.yaml',wide)])],...(wide===undefined?{}:{screens:[{logical:'settings.yaml',files:[{path:'settings.rect-480x320.yaml',shape:'rect',size:[480,320]},{path:'settings.yaml',fallback:true}]}]})};
 return directory(id,{'interface.yaml':file(text),'package.yaml':file(JSON.stringify(manifest)),'home.yaml':file(home),'settings.yaml':file(settings),...(wide===undefined?{}:{'settings.rect-480x320.yaml':file(wide)})});
}
it('should discover an arbitrary installation and resolve only its declared members',async()=>{
 const result=await discover_sd_interfaces(directory('sd',{interfaces:directory('interfaces',{'workshop':installation('workshop')})}),crypto);
 expect(result.ok).toBe(true);if(!result.ok)return;
 expect(result.value.interfaces.map(item=>item.metadata.id)).toEqual(['workshop']);
 const source=result.value.interfaces[0]!.source();const signal=new AbortController().signal;
 expect((await source.read('home.yaml',1000,signal)).ok).toBe(true);
 expect((await source.read('../outside',1000,signal)).ok).toBe(false);
 source.dispose();expect((await source.read('home.yaml',1000,signal)).ok).toBe(false);
});
it('should omit malformed metadata and report its installation name',async()=>{
 const result=await discover_sd_interfaces(directory('sd',{interfaces:directory('interfaces',{'broken':installation('broken',value=>{value.description='';})})}),crypto);
 expect(result.ok).toBe(true);if(!result.ok)return;expect(result.value.interfaces).toHaveLength(0);expect(result.value.rejected[0]?.id).toBe('broken');
});
it('should omit missing, tampered and case-colliding installations',async()=>{
 const valid=installation('alpha');const original=valid.getFileHandle.bind(valid);
 const tampered:DirectoryHandle={...valid,getFileHandle:async name=>name==='interface.yaml'?file('{"schema_version":"0.1","id":"alpha","title":"tampered","description":"Changed after manifest"}'):original(name)};
 const result=await discover_sd_interfaces(directory('sd',{interfaces:directory('interfaces',{alpha:tampered,missing:directory('missing',{}),beta:installation('beta'),Beta:installation('beta')})}),crypto);
 expect(result.ok).toBe(true);if(!result.ok)return;expect(result.value.interfaces).toHaveLength(0);expect(result.value.rejected.map(item=>item.id)).toContain('alpha');expect(result.value.rejected.map(item=>item.id)).toContain('missing');
});
it('should reject a missing interface root and bound the installation count',async()=>{
 expect((await discover_sd_interfaces(directory('sd',{}),crypto)).ok).toBe(false);
 const folders=Object.fromEntries(Array.from({length:65},(_,index)=>[`panel${index}`,installation(`panel${index}`)]));
 expect((await discover_sd_interfaces(directory('sd',{interfaces:directory('interfaces',folders)}),crypto)).ok).toBe(false);
});
it('should require the selector button in every per-size candidate of Settings, not only the fallback',async()=>{
 const with_selector=JSON.stringify({schema_version:'0.1',id:'settings-wide',root:{kind:'button',id:'switch',events:{activate:[{kind:'navigate',target:'shared/device-v1/responsive/interfaces.yaml',mode:'push'}]}}});
 const without_selector=JSON.stringify({schema_version:'0.1',id:'settings-wide',root:{kind:'text',id:'plain',text:'No selector'}});
 const result=await discover_sd_interfaces(directory('sd',{interfaces:directory('interfaces',{good:installation('good',undefined,with_selector),bad:installation('bad',undefined,without_selector)})}),crypto);
 expect(result.ok).toBe(true);if(!result.ok)return;
 expect(result.value.interfaces.map(item=>item.metadata.id)).toEqual(['good']);
 expect(result.value.rejected.map(item=>item.id)).toEqual(['bad']);
});
