import type { Action, ComponentRegistry, Limits, NodeDefinition, PackageMetadata, Result } from '@smoothie-control/contracts';
import { decode_screen, decode_theme, normalize_content_path } from '@smoothie-control/core';
import type { ContentFiles } from '../content/content_files';
import { is_yaml_path } from '../content/media_types';
import { failure, success } from '../result';
export interface InterfaceGraphNode { readonly path:string;readonly screen_id:string;readonly title:string }
export interface InterfaceGraphEdge { readonly id:string;readonly from:string;readonly to?:string;readonly kind:'navigate'|'back';readonly label:string;readonly mode?:'push'|'replace';readonly conditions:readonly string[] }
export interface InterfaceGraph { readonly interface_id:string;readonly generation:number;readonly package_id:string;readonly entry_screen:string;readonly nodes:readonly InterfaceGraphNode[];readonly edges:readonly InterfaceGraphEdge[];readonly warnings:readonly string[] }
/**
 * Inspect the stored YAML files of one interface (screens only: package/interface metadata and themes are skipped)
 * without dispatching screen lifecycle or machine actions. `generation` is the content generation that was read.
 */
export async function read_interface_graph(content_files:ContentFiles,interface_id:string,metadata:PackageMetadata,limits:Limits,registry:ComponentRegistry):Promise<Result<InterfaceGraph>> {
 const nodes:InterfaceGraphNode[]=[];const edges:InterfaceGraphEdge[]=[];const warnings:string[]=[];
 const generation=content_files.generation(interface_id);
 const stale=():Result<never>=>failure('stale_graph','Interface files changed while the map was loading. Reopen the map.');
 const listed=await content_files.paths(interface_id);if(!listed.ok)return listed;
 {
  for(const source_path of listed.value){
   if(!is_yaml_path(source_path)||source_path===metadata.theme||source_path==='package.yaml'||source_path==='interface.yaml')continue;
   // Decoding a screen takes 30 to 110 ms and stored files answer at once: let the page draw between two screens.
   await new Promise(resolve=>setTimeout(resolve,0));
   if(content_files.generation(interface_id)!==generation)return stale();
   const bytes=await content_files.read(interface_id,source_path,limits.max_document_bytes);
   if(content_files.generation(interface_id)!==generation)return stale();
   if(!bytes.ok){warnings.push(`${source_path}: ${bytes.error.message}`);continue;}
   const decoded=decode_screen(bytes.value,limits,source_path,{registry});if(!decoded.ok){if(!decode_theme(bytes.value,limits,source_path).ok)warnings.push(`${source_path}: ${decoded.error.message}`);continue;}
   const screen=decoded.value;nodes.push({path:source_path,screen_id:screen.id,title:screen.title??screen.id});
   const alias=screen.extensions?.['smoothie-control:route-alias'];
   if (alias && typeof alias==='object' && 'target' in alias && typeof alias.target==='string') {
    edges.push({id:`edge-${edges.length}`,from:source_path,to:alias.target,kind:'navigate',label:'Compatibility route',conditions:[]});
    continue;
   }
   function actions(items:readonly Action[]|undefined,label:string,conditions:readonly string[]):void {
    for(const action of items??[]){const conditional=action.if?[...conditions,action.if]:conditions;
     if(action.kind==='navigate'){const path=normalize_content_path(action.target);edges.push({id:`edge-${edges.length}`,from:source_path,to:path.ok?path.value:action.target,kind:'navigate',label,mode:action.mode,conditions:conditional});}
     if(action.kind==='back')edges.push({id:`edge-${edges.length}`,from:source_path,kind:'back',label,conditions:conditional});
     if(action.kind==='run_plugin'){const warning=`${source_path}: plugin ${action.plugin_id} may create screens or navigation at runtime; these cannot be inferred from YAML.`;if(!warnings.includes(warning))warnings.push(warning);}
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
   for(const [index,variant] of (screen.variants??[]).entries())tree(variant.root,[`page variant ${index+1}`,...(variant.when?[variant.when]:[])]);
  }
  if(content_files.generation(interface_id)!==generation)return stale();
  const paths=new Set(nodes.map(node=>node.path));for(const edge of edges)if(edge.to&&!paths.has(edge.to))warnings.push(`${edge.from}: navigation target ${edge.to} is not an available decoded screen.`);
  return success({interface_id,generation,package_id:metadata.package_id,entry_screen:metadata.entry_screen,nodes,edges,warnings});
 }
}
