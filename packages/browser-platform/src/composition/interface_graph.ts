import type { Action, ComponentRegistry, Limits, NodeDefinition, PackageManifest, Result, ScreenFileSet } from '@smoothie-control/contracts';
import { decode_screen, decode_theme, normalize_content_path, representative_screen_file } from '@smoothie-control/core';
import type { PackageRepository } from '../content/package_repository';
import { success } from '../result';
/** `path` is the logical screen path; `source_file` and `file_count` appear when the logical screen ships per-size files (the decoded document is its fallback or first candidate). */
export interface InterfaceGraphNode { readonly path:string;readonly screen_id:string;readonly title:string;readonly source_file?:string;readonly file_count?:number }
export interface InterfaceGraphEdge { readonly id:string;readonly from:string;readonly to?:string;readonly kind:'navigate'|'back';readonly label:string;readonly mode?:'push'|'replace';readonly conditions:readonly string[] }
export interface InterfaceGraph { readonly revision:string;readonly package_id:string;readonly entry_screen:string;readonly nodes:readonly InterfaceGraphNode[];readonly edges:readonly InterfaceGraphEdge[];readonly warnings:readonly string[] }
/** Inspect immutable admitted content without dispatching screen lifecycle or machine actions. */
export async function read_interface_graph(repository:PackageRepository,revision:string,manifest:PackageManifest,limits:Limits,registry:ComponentRegistry):Promise<Result<InterfaceGraph>> {
 const nodes:InterfaceGraphNode[]=[];const edges:InterfaceGraphEdge[]=[];const warnings:string[]=[];
 const release=repository.pin(revision);
 try {
  const owners=new Map<string,ScreenFileSet>();for(const set of manifest.screens??[])for(const entry of set.files)owners.set(entry.path,set);
  for(const file of manifest.files){
   const set=owners.get(file.path);if(set&&representative_screen_file(set)!==file.path)continue;
   const node_path=set?set.logical:file.path;
   if(!(file.media_type.includes('yaml')||file.path.endsWith('.yaml')||file.path.endsWith('.yml'))||file.path===manifest.theme||file.media_type==='application/vnd.smoothie-control.theme+yaml')continue;
   const bytes=await repository.read(revision,file.path,limits.max_document_bytes);if(!bytes.ok){warnings.push(`${file.path}: ${bytes.error.message}`);continue;}
   const decoded=decode_screen(bytes.value,limits,file.path,{registry});if(!decoded.ok){if(!decode_theme(bytes.value,limits,file.path).ok)warnings.push(`${file.path}: ${decoded.error.message}`);continue;}
   const screen=decoded.value;nodes.push({path:node_path,screen_id:screen.id,title:screen.title??screen.id,...(set?{source_file:file.path,file_count:set.files.length}:{})});
   function actions(items:readonly Action[]|undefined,label:string,conditions:readonly string[]):void {
    for(const action of items??[]){const conditional=action.if?[...conditions,action.if]:conditions;
     if(action.kind==='navigate'){const path=normalize_content_path(action.target);edges.push({id:`edge-${edges.length}`,from:node_path,to:path.ok?path.value:action.target,kind:'navigate',label,mode:action.mode,conditions:conditional});}
     if(action.kind==='back')edges.push({id:`edge-${edges.length}`,from:node_path,kind:'back',label,conditions:conditional});
     if(action.kind==='run_plugin'){const warning=`${node_path}: plugin ${action.plugin_id} may create screens or navigation at runtime; these cannot be inferred from YAML.`;if(!warnings.includes(warning))warnings.push(warning);}
     if(action.kind==='start_timer')actions(action.then,`${label} · timer ${action.key}`,conditional);
    }
   }
   function tree(node:NodeDefinition,conditions:readonly string[]):void {
    const conditional=[...conditions,...(node.visible_when?[`visible: ${node.visible_when}`]:[]),...(node.enabled_when?[`enabled: ${node.enabled_when}`]:[])];
    const label=node.a11y?.label??node.label??node.text??node.id;
    for(const [event,items] of Object.entries(node.events??{}))actions(items,`${label} · ${event}`,conditional);
    for(const trigger of node.on_change??[])actions(trigger.then,`${label} · change ${trigger.id}`,conditional);
    for(const child of node.children??[])tree(child,conditional);
   }
   actions(screen.on_enter,'On enter',[]);actions(screen.on_leave,'On leave',[]);
   for(const trigger of screen.on_change??[])actions(trigger.then,`Change ${trigger.id}`,[]);
   tree(screen.root,[]);
  }
  const paths=new Set(nodes.map(node=>node.path));for(const edge of edges)if(edge.to&&!paths.has(edge.to))warnings.push(`${edge.from}: navigation target ${edge.to} is not an available decoded screen.`);
  return success({revision,package_id:manifest.package_id,entry_screen:manifest.entry_screen,nodes,edges,warnings});
 } finally {release();}
}
