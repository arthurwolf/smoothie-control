// External
import {expect,it} from 'bun:test';
// Ours
import {discover_sd_interfaces} from '../content/interface_catalogue';
import {browser_interface_id,choose_interface,interface_content_path,parse_interface_id} from '../content/interface_ids';
import type {DirectoryHandle,FileHandle} from '../content/directory_source';

type Node=DirectoryHandle|FileHandle;
/** In-memory directory grants exercise discovery without filesystem or real SD writes. */
function directory(name:string,children:Record<string,Node>):DirectoryHandle{return {kind:'directory',name,async *entries(){for(const entry of Object.entries(children))yield entry;},async getDirectoryHandle(key){const child=children[key];if(!child||child.kind!=='directory')throw new Error('Missing directory');return child;},async getFileHandle(key){const child=children[key];if(!child||child.kind!=='file')throw new Error('Missing file');return child;}};}
const file=(text:string):FileHandle=>({kind:'file',getFile:async()=>new File([text],'fixture')});
const home=JSON.stringify({schema_version:'0.1',id:'home',root:{kind:'button',id:'title',text:'Home',events:{activate:[{kind:'navigate',target:'shared/device-v1/responsive/interfaces.yaml',mode:'push'}]}}});
const selector=JSON.stringify({schema_version:'0.1',id:'interfaces',root:{kind:'label',id:'title',text:'Interfaces'}});
/** One interface folder: metadata-only package.yaml (optionally with a legacy `files:` list), interface.yaml and home. */
function interface_folder(id:string,options:{metadata?:(value:Record<string,unknown>)=>void;legacy_files?:boolean;omit?:string;required_content?:readonly string[]}={}):DirectoryHandle{
 const metadata:Record<string,unknown>={schema_version:'0.1',id,title:`Workshop ${id}`,description:'Installed independently of built-in families.'};options.metadata?.(metadata);
 const package_yaml:Record<string,unknown>={schema_version:'0.1',package_id:`custom.${id}`,package_version:'1',entry_screen:'home.yaml'};
 if(options.legacy_files)package_yaml.files=[{path:'home.yaml',byte_length:1,sha256:'00'.repeat(32),media_type:'application/yaml'}];
 if(options.required_content)package_yaml.required_content=options.required_content;
 const files:Record<string,Node>={'package.yaml':file(JSON.stringify(package_yaml)),'interface.yaml':file(JSON.stringify(metadata)),'home.yaml':file(home)};
 if(options.omit)delete files[options.omit];
 return directory(id,files);
}
const shared=():DirectoryHandle=>directory('shared',{'device-v1':directory('device-v1',{responsive:directory('responsive',{'interfaces.yaml':file(selector)})})});
/** An SD root with `data/screens/src/<children>`. */
const card=(children:Record<string,Node>):DirectoryHandle=>directory('sd',{data:directory('data',{screens:directory('screens',{src:directory('src',children)})})});

it('should list only interface folders: shared and dot-prefixed folders are not interfaces',async()=>{
 const result=await discover_sd_interfaces(card({cnc:interface_folder('cnc'),shared:shared(),'.incoming-x':interface_folder('x')}));
 expect(result.ok).toBe(true);if(!result.ok)return;
 expect(result.value.interfaces.map(item=>item.interface_id)).toEqual(['sd:cnc']);
 expect(result.value.interfaces[0]!.metadata.id).toBe('cnc');
 expect(result.value.rejected).toEqual([]);
});
it('should read the folder files and the shared library by interface path, and nothing outside them',async()=>{
 const result=await discover_sd_interfaces(card({cnc:interface_folder('cnc'),shared:shared()}));
 expect(result.ok).toBe(true);if(!result.ok)return;
 const source=result.value.interfaces[0]!.source();const signal=new AbortController().signal;
 expect(source.interface_id).toBe('sd:cnc');
 const paths=await source.paths(signal);expect(paths.ok&&[...paths.value].sort()).toEqual(['home.yaml','interface.yaml','package.yaml','shared/device-v1/responsive/interfaces.yaml']);
 const read=await source.read('shared/device-v1/responsive/interfaces.yaml',4096,signal);
 expect(read.ok&&new TextDecoder().decode(read.value)).toBe(selector);
 expect((await source.read('home.yaml',4096,signal)).ok).toBe(true);
 expect((await source.read('../outside',1000,signal)).ok).toBe(false);
 source.dispose();expect((await source.read('home.yaml',1000,signal)).ok).toBe(false);
});
it('should accept a package.yaml that still carries a legacy files list',async()=>{
 const result=await discover_sd_interfaces(card({laser:interface_folder('laser',{legacy_files:true})}));
 expect(result.ok&&result.value.interfaces.map(item=>item.interface_id)).toEqual(['sd:laser']);
 if(result.ok)expect(result.value.interfaces[0]!.package.warnings.length).toBeGreaterThan(0);
});
it('rejects a shared-task consumer with a missing callback and keeps standalone packages available',async()=>{
 const task='shared/machine-v1/jobs.yaml';
 const result=await discover_sd_interfaces(card({
  shared:directory('shared',{'machine-v1':directory('machine-v1',{'jobs.yaml':file(home)})}),
  standalone:interface_folder('standalone'),
  complete:interface_folder('complete',{required_content:[task,'home.yaml']}),
  broken:interface_folder('broken',{required_content:[task,'job-review.yaml']}),
 }));
 expect(result.ok).toBe(true);
 if(!result.ok)return;
 expect(result.value.interfaces.map(item=>item.interface_id)).toEqual(['sd:complete','sd:standalone']);
 expect(result.value.rejected).toEqual([{id:'broken',interface_id:'sd:broken',message:'Required content job-review.yaml not found.'}]);
 const signal=new AbortController().signal;
 const [consumer,standalone]=result.value.interfaces.map(item=>item.source());
 const consumer_paths=await consumer!.paths(signal);
 expect(consumer_paths.ok&&consumer_paths.value.includes(task)).toBe(true);
 expect((await consumer!.read(task,4096,signal)).ok).toBe(true);
 const paths=await standalone!.paths(signal);
 expect(paths.ok&&paths.value.includes(task)).toBe(false);
 expect(await standalone!.read(task,4096,signal)).toMatchObject({ok:false,error:{code:'content_missing'}});
});
it('should list invalid folders with their error and never as selectable interfaces',async()=>{
 const result=await discover_sd_interfaces(card({
  broken:interface_folder('broken',{metadata:value=>{value.description='';}}),
  renamed:interface_folder('other'),
  nopackage:interface_folder('nopackage',{omit:'package.yaml'}),
  nohome:interface_folder('nohome',{omit:'home.yaml'}),
  Upper:interface_folder('upper'),
  good:interface_folder('good'),
 }));
 expect(result.ok).toBe(true);if(!result.ok)return;
 expect(result.value.interfaces.map(item=>item.interface_id)).toEqual(['sd:good']);
 expect(result.value.rejected.map(item=>item.id).sort()).toEqual(['Upper','broken','nohome','nopackage','renamed']);
 expect(result.value.rejected.find(item=>item.id==='nohome')?.message).toContain('Entry screen');
 expect(result.value.rejected.find(item=>item.id==='nopackage')?.interface_id).toBe('sd:nopackage');
});
it('should reject a card without data/screens/src and bound the interface count',async()=>{
 expect((await discover_sd_interfaces(directory('sd',{interfaces:directory('interfaces',{cnc:interface_folder('cnc')})}))).ok).toBe(false);
 const folders=Object.fromEntries(Array.from({length:65},(_,index)=>[`panel${index}`,interface_folder(`panel${index}`)]));
 expect((await discover_sd_interfaces(card(folders))).ok).toBe(false);
});
it('should use the flash root name in interface ids when scanning the interface flash',async()=>{
 const result=await discover_sd_interfaces(card({cnc:interface_folder('cnc')}),'flash');
 expect(result.ok&&result.value.interfaces.map(item=>item.interface_id)).toEqual(['flash:cnc']);
});
it('should map interface paths, parse ids and choose the boot interface like the firmware',()=>{
 expect(interface_content_path('sd:cnc','home.yaml')).toBe('data/screens/src/cnc/home.yaml');
 expect(interface_content_path('sd:cnc','shared/device-v1/a.yaml')).toBe('data/screens/src/shared/device-v1/a.yaml');
 expect(interface_content_path('sd:cnc','shared/')).toBeUndefined();
 expect(interface_content_path('builtin:demo','home.yaml')).toBeUndefined();
 expect(interface_content_path('sd:cnc','../x.yaml')).toBeUndefined();
 expect(parse_interface_id('sd:cnc')).toEqual({root:'sd',folder:'cnc'});
 expect(parse_interface_id('usb:cnc')).toBeUndefined();
 expect(parse_interface_id('sd:Cnc')).toBeUndefined();
 const entries=[{interface_id:'flash:a',root:'flash' as const,valid:true},{interface_id:'sd:b',root:'sd' as const,valid:false},{interface_id:'sd:c',root:'sd' as const,valid:true}];
 expect(choose_interface(entries,'flash:a')).toBe('flash:a');
 expect(choose_interface(entries,'sd:b')).toBe('sd:c');
 expect(choose_interface(entries,undefined)).toBe('sd:c');
 expect(choose_interface([entries[0]!],undefined)).toBe('flash:a');
 expect(choose_interface([],'builtin:demo')).toBe('builtin:demo');
 expect(choose_interface([],undefined)).toBe('builtin:demo');
 expect(browser_interface_id('smoothie-control.demo.fdm')).toBe('browser:smoothie-control-demo-fdm');
 expect(browser_interface_id('3D.Printer')).toBe('browser:p-3d-printer');
});

it('checks sibling requirements in one directory and skips unused machine subtrees', async () => {
    const names = ['a.yaml', 'b.yaml', 'c.yaml', 'd.yaml'];
    const prefix = 'shared/machine-v1/jobs/';
    const required_content = names.map(name => prefix + name);
    const jobs = directory('jobs', Object.fromEntries(names.map(name => [name, file(home)])));
    let listings = 0;
    let lookups = 0;
    let unused = 0;
    const library = directory('shared', {
        'machine-v1': directory('machine-v1', {
            jobs: {
                ...jobs,
                async *entries() { ++listings; yield* jobs.entries(); },
                async getFileHandle(name) { ++lookups; return jobs.getFileHandle(name); },
            },
            other: {
                ...directory('other', {}),
                async *entries() { ++unused; yield* directory('empty', {}).entries(); },
            },
        }),
    });
    const result = await discover_sd_interfaces(card({ cnc: interface_folder('cnc', { required_content }), shared: library }));
    if (!result.ok) throw new Error(result.error.message);
    expect(result.value.rejected).toEqual([]);
    expect(listings).toBe(1);
    expect(lookups).toBe(0);
    const source = result.value.interfaces[0]!.source();
    const paths = await source.paths(new AbortController().signal);
    expect(paths.ok && paths.value.filter(path => path.startsWith(prefix))).toEqual(required_content);
    expect(unused).toBe(0);
    source.dispose();
});

it('reports the first missing file in package order when checks share a parent directory', async () => {
    const required_content = ['shared/machine-v1/a.yaml', 'shared/machine-v1/b.yaml', 'shared/machine-v1/c.yaml', 'shared/machine-v1/d.yaml'];
    const library = directory('shared', { 'machine-v1': directory('machine-v1', {
        'a.yaml': file(home), 'b.yaml': directory('b.yaml', {}), 'd.yaml': file(home),
    }) });
    const result = await discover_sd_interfaces(card({ cnc: interface_folder('cnc', { required_content }), shared: library }));
    if (!result.ok) throw new Error(result.error.message);
    expect(result.value.interfaces).toEqual([]);
    expect(result.value.rejected[0]?.message).toContain('shared/machine-v1/b.yaml');
});
