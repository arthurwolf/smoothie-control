// Interfaces as plain folders under data/screens/src/ (plan §3.2, Task 1.10). Mirrors the firmware
// InterfaceCatalogue (firmware/components/sc_platform/storage/interface_folders.cpp): it reads only package.yaml
// (metadata, any legacy `files:` list ignored), interface.yaml and required file existence. No hashes, no screen
// decoding: screens are checked when they are opened.
// External
import { decode_interface_metadata, decode_package_metadata } from '@smoothie-control/core';
import { DEFAULT_LIMITS, type InterfaceMetadata, type PackageMetadata, type Result } from '@smoothie-control/contracts';
// Ours
import { success, failure, boundary_error } from '../result';
import { directory_source, type DirectoryHandle } from './directory_source';
import { bounded_stream, DEFAULT_PACKAGE_LIMITS, type PackageSource } from './source';
import { interface_content_path, interface_id_for, is_catalogue_folder, MAX_INTERFACES, SHARED_FOLDER, shared_package_path, SOURCE_PREFIX, valid_interface_folder } from './interface_ids';

const METADATA_LIMIT = 262144;
const INTERFACE_YAML_LIMIT = 4096;
const MAX_ENTRIES_PER_ROOT = 256;

/** A valid, selectable interface folder. `metadata.id` is the folder name; `interface_id` adds the root (`sd:cnc`). */
export interface InstalledInterface {readonly interface_id:string;readonly folder:string;readonly metadata:InterfaceMetadata;readonly package:PackageMetadata;readonly source:()=>PackageSource}
/** A listed folder that cannot be selected, with its reason (shown by the chooser, never auto-selected). */
export interface RejectedInterface {readonly id:string;readonly interface_id:string;readonly message:string}
export interface InterfaceCatalogue {readonly interfaces:readonly InstalledInterface[];readonly rejected:readonly RejectedInterface[]}

/** Resolve a directory below the granted root; undefined when any segment is missing or is a file. */
async function directory_at(root:DirectoryHandle,segments:readonly string[]):Promise<DirectoryHandle|undefined>{
 let directory=root;
 for(const segment of segments){
  let found:DirectoryHandle|undefined;
  for await(const [name,handle] of directory.entries())if(name===segment){found=handle.kind==='directory'?handle:undefined;break;}
  if(!found)return undefined;directory=found;
 }
 return directory;
}
/** Read one bounded file below `directory` by a normalized relative path. */
async function read_below(directory:DirectoryHandle,relative:string,max:number,signal:AbortSignal):Promise<Result<Uint8Array>>{
 try{
  const parts=relative.split('/');let current=directory;
  for(const part of parts.slice(0,-1))current=await current.getDirectoryHandle(part);
  const file=await(await current.getFileHandle(parts.at(-1)!)).getFile();
  if(file.size>max)return failure('byte_limit',`${relative} exceeds its read limit.`,false);
  return bounded_stream(file,max,signal);
 }catch(error){return {ok:false,error:boundary_error(error,`Read SD interface file ${relative}`)};}
}
interface RequiredFolder {
    root: DirectoryHandle;
    parent: string;
    missing: Map<string, string>;
}

/** Resolve one parent per set of siblings. Keep the requested order for diagnostics. */
async function check_folder(group: RequiredFolder): Promise<void> {
    let directory = group.root;
    try {
        if (group.parent) {
            for (const segment of group.parent.split('/')) directory = await directory.getDirectoryHandle(segment);
        }
    } catch { return; }
    if (group.missing.size >= 4) {
        try {
            let scanned = 0;
            for await (const [name, handle] of directory.entries()) {
                if (handle.kind === 'file') group.missing.delete(name);
                if (!group.missing.size) return;
                if (++scanned >= DEFAULT_PACKAGE_LIMITS.max_files) break;
            }
        } catch {
            // Some grants allow direct reads but cannot enumerate the directory.
        }
    }
    for (const name of group.missing.keys()) {
        try {
            await directory.getFileHandle(name);
            group.missing.delete(name);
        } catch { /* Leave this name for the caller's diagnostic. */ }
    }
}

/** Validate paths using the same engine as the card reader before any lookup. */
async function missing_member(input: {
    interface_id: string;
    folder: DirectoryHandle;
    shared: DirectoryHandle | undefined;
    paths: readonly string[];
}): Promise<string | undefined> {
    const groups = new Map<string, RequiredFolder>();
    const missing = new Set<string>();
    const prefix = SHARED_FOLDER + '/';
    for (const path of input.paths) {
        const is_shared = path.startsWith(prefix);
        const root = is_shared ? input.shared : input.folder;
        if (!root || !interface_content_path(input.interface_id, path)) {
            missing.add(path);
            break;
        }
        const relative = is_shared ? path.slice(prefix.length) : path;
        const slash = relative.lastIndexOf('/');
        const key = path.slice(0, path.lastIndexOf('/') + 1);
        let group = groups.get(key);
        if (!group) {
            group = { root, parent: slash < 0 ? '' : relative.slice(0, slash), missing: new Map() };
            groups.set(key, group);
        }
        group.missing.set(relative.slice(slash + 1), path);
    }
    for (const group of groups.values()) {
        await check_folder(group);
        for (const path of group.missing.values()) missing.add(path);
    }
    return input.paths.find(path => missing.has(path));
}

/** Prune unused machine tasks before walking their subdirectories. */
function shared_filter(required: ReadonlySet<string>): (name: string, is_directory: boolean) => boolean {
    const parents = new Set<string>();
    for (const path of required) {
        for (let at = path.indexOf('/'); at >= 0; at = path.indexOf('/', at + 1)) {
            parents.add(path.slice(0, at + 1));
        }
    }
    return (name, is_directory) => {
        const path = SHARED_FOLDER + '/' + name + (is_directory ? '/' : '');
        return shared_package_path(path, is_directory ? parents : required);
    };
}

/**
 * The PackageSource of one interface folder: its own files plus the card-wide shared library as `shared/<rest>`
 * (firmware `interface_content_path`). A local `shared/` subfolder is unreachable on the device and is not listed.
 */
function folder_source(input:{interface_id:string;title:string;card:DirectoryHandle;folder:DirectoryHandle;shared?:DirectoryHandle;required:ReadonlySet<string>}):PackageSource{
 const prefix = SHARED_FOLDER + '/';
 const local = directory_source(input.folder, {
    ...DEFAULT_PACKAGE_LIMITS,
    include: (path, is_directory) => !is_directory || path !== SHARED_FOLDER,
 });
 const shared = input.shared ? directory_source(input.shared, {
    ...DEFAULT_PACKAGE_LIMITS,
    include: shared_filter(input.required),
 }) : undefined;
 let disposed = false;
 return {label:input.title,inventory:'complete', independent_reads: true,interface_id:input.interface_id,card:input.card,
  async paths(signal){
   if(disposed)return failure('disposed','SD source closed.',false);
   const own=await local.paths(signal);if(!own.ok)return own;
   const library=shared?await shared.paths(signal):success<readonly string[]>([]);if(!library.ok)return library;
   return success([...own.value, ...library.value.map(path => prefix + path)]);
  },
  async read(path,max_bytes,signal){
   if(disposed||signal.aborted)return failure('cancelled','SD source closed or cancelled.');
   if(!shared_package_path(path,input.required))return failure('content_missing','The interface does not use this shared machine task.',false);
   const mapped=interface_content_path(input.interface_id,path);if(!mapped)return failure('invalid_path',`Invalid interface path ${path}.`,false);
   if(mapped.startsWith(SOURCE_PREFIX+prefix))return shared?shared.read(path.slice(prefix.length),max_bytes,signal):failure('content_missing','The SD card has no shared library.',false);
   return local.read(path,max_bytes,signal);
  },
  dispose(){disposed=true;local.dispose();shared?.dispose();}};
}

/**
 * Discover interface folders under `data/screens/src/` of an explicitly granted SD (or flash) root, once per grant or
 * refresh. Sorted by folder name; names starting with `.` and the reserved `shared` are ignored; invalid folders are
 * returned in `rejected` with their error.
 */
export async function discover_sd_interfaces(root:DirectoryHandle,content_root:'sd'|'flash'='sd'):Promise<Result<InterfaceCatalogue>>{
 const interfaces:InstalledInterface[]=[];const rejected:RejectedInterface[]=[];const signal=new AbortController().signal;
 try{
  const source_root=await directory_at(root,SOURCE_PREFIX.slice(0,-1).split('/'));
  if(!source_root)return failure('interface_catalogue_root',`The ${content_root} root has no ${SOURCE_PREFIX} folder.`,false);
  const folders:[string,DirectoryHandle][]=[];let shared:DirectoryHandle|undefined;let count=0;const folded=new Map<string,number>();
  for await(const [name,handle] of source_root.entries()){
   if(++count>MAX_ENTRIES_PER_ROOT)return failure('interface_catalogue_limit',`${SOURCE_PREFIX} has more than ${MAX_ENTRIES_PER_ROOT} entries.`,false);
   if(handle.kind!=='directory')continue;
   if(name===SHARED_FOLDER){shared=handle;continue;}
   if(!is_catalogue_folder(name))continue;
   folded.set(name.toLowerCase(),(folded.get(name.toLowerCase())??0)+1);folders.push([name,handle]);
  }
  if(folders.length>MAX_INTERFACES)return failure('interface_limit',`At most ${MAX_INTERFACES} interface folders are supported.`,false);
  for(const [folder,handle] of folders.sort(([a],[b])=>a<b?-1:a>b?1:0)){
   const interface_id=interface_id_for(content_root,folder);
   const reject=(message:string):void=>{rejected.push({id:folder,interface_id,message});};
   if(!valid_interface_folder(folder)){reject("Folder names start with a-z and use up to 48 of a-z, 0-9, '_' or '-'.");continue;}
   if(folded.get(folder.toLowerCase())!==1){reject('Case-colliding interface folder.');continue;}
   const package_bytes=await read_below(handle,'package.yaml',METADATA_LIMIT,signal);
   if(!package_bytes.ok){reject(`package.yaml: ${package_bytes.error.message}`);continue;}
   const package_metadata=decode_package_metadata(package_bytes.value,DEFAULT_LIMITS);
   if(!package_metadata.ok){reject(`package.yaml: ${package_metadata.error.message}`);continue;}
   const interface_bytes=await read_below(handle,'interface.yaml',INTERFACE_YAML_LIMIT,signal);
   if(!interface_bytes.ok){reject(`interface.yaml: ${interface_bytes.error.message}`);continue;}
   const metadata=decode_interface_metadata(interface_bytes.value,folder,DEFAULT_LIMITS);
   if(!metadata.ok){reject(`interface.yaml: ${metadata.error.message}`);continue;}
   const entry = package_metadata.value.entry_screen;
   const missing = await missing_member({
       interface_id, folder: handle, shared,
       paths: [entry, ...(package_metadata.value.required_content ?? [])],
   });
   if (missing !== undefined) {
       reject(missing === entry ? `Entry screen ${entry} not found.` : `Required content ${missing} not found.`);
       continue;
   }
   const folder_handle=handle;const shared_handle=shared;
   const required=new Set(package_metadata.value.required_content);
   interfaces.push({interface_id,folder,metadata:metadata.value,package:package_metadata.value,source:()=>folder_source({interface_id,title:metadata.value.title,card:root,folder:folder_handle,required,...(shared_handle?{shared:shared_handle}:{})})});
  }
  return success({interfaces,rejected});
 }catch(error){return {ok:false,error:boundary_error(error,'Discover SD interfaces')};}
}
