<template>
 <div class="interface-graph-launch">
  <button class="quiet-button" :disabled="!shell.snapshot?.selected_interface_id" @click="open_graph"><IconSitemap :size="17"/>Screen graph</button>
  <dialog ref="dialog" class="interface-graph-dialog" aria-labelledby="interface-graph-title" @click="close_backdrop" @close="on_dialog_close">
   <header class="graph-header"><div><h2 id="interface-graph-title">Interface screen graph</h2><p>{{ graph?.package_id ?? 'Selected interface' }} · {{ graph?.nodes.length ?? 0 }} screens</p></div><button class="icon-button" aria-label="Close screen graph" @click="dialog?.close()"><IconX :size="20"/></button></header>
   <div class="graph-toolbar"><input ref="search_input" v-model="search" type="search" aria-label="Find a screen" placeholder="Title, action or path…" @keydown.enter.prevent="focus_match" autofocus/>
    <button @click="toggle_routes">{{ all_routes?'Show local routes':'Show all routes' }}</button><button @click="fit_graph">{{ all_routes ? 'Fit all' : 'Fit neighbours' }}</button><button @click="focus_current">Current screen</button><button aria-label="Zoom out" @click="zoom_at(.8)">−</button><span>{{ Math.round(scale*100) }}%</span><button aria-label="Zoom in" @click="zoom_at(1.25)">+</button></div>
   <p class="graph-help">Enter focuses the first match. Press Enter again to open its preview and run its entry actions. The local map shows the first match or current screen and its direct neighbours. Drag to pan. Dashed lines require conditions. The list shows every action and its conditions.</p>
   <p v-if="loading" role="status">Reading interface screens…</p><p v-if="error" role="alert" class="notice error">{{ error }} <button @click="retry_graph">Retry graph</button></p>
   <p v-if="shell.snapshot?.runtime.last_error" role="alert" class="notice error">Runtime: {{ shell.snapshot.runtime.last_error.message }}</p>
   <div class="graph-body">
    <div ref="viewport" class="graph-viewport" @pointerdown="start_pan" @pointermove="move_pan" @pointerup="end_pan" @pointercancel="end_pan" @wheel.prevent="wheel_zoom">
     <svg width="100%" height="100%" role="group" aria-label="Screen navigation map">
      <defs><marker id="screen-graph-arrow" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse"><path d="M 0 0 L 10 5 L 0 10 z" fill="currentColor"/></marker></defs>
      <g :transform="`translate(${offset.x} ${offset.y}) scale(${scale})`">
       <g v-for="edge in drawable_edges" :key="edge.id" class="graph-edge" :class="{'is-conditional':edge.conditions.length>0}"><path :d="edge_path(edge.from,edge.to!)" marker-end="url(#screen-graph-arrow)"/><title>{{ edge.label }}{{ edge.conditions.length ? ' · '+edge.conditions.join(' · ') : '' }}</title><text v-if="scale>=0.65 && !all_routes" :x="edge_label(edge.from,edge.to!).x" :y="edge_label(edge.from,edge.to!).y">{{ edge.label.slice(0,30) }}</text></g>
       <foreignObject v-for="node in visible_nodes" :key="node.path" :x="positions.get(node.path)?.x ?? 0" :y="positions.get(node.path)?.y ?? 0" width="236" height="86">
        <button class="graph-node" tabindex="-1" :class="{'is-current':is_current(node),'is-dimmed':all_routes && !matches(node)}" :aria-current="is_current(node)?'page':undefined" :disabled="jumping || loading" :title="node.path" @pointerdown.stop @click="go_to(node.path)"><span class="graph-node-status">{{ is_current(node)?'CURRENT SCREEN':search.trim() && node.path===center_path?'FIRST MATCH':node.path===graph?.entry_screen?'ENTRY SCREEN':'SCREEN' }}</span><strong>{{ screen_label(node) }}</strong><small>{{ node.path }}</small></button>
       </foreignObject>
      </g>
     </svg>
     <p v-if="graph && !graph.nodes.length" class="graph-empty">No authored screens were found in this package.</p>
    </div>
    <aside class="graph-screen-list" aria-label="Screens and routes"><p v-if="shell.snapshot?.runtime.screen_id">Preview · <strong>{{ shell.snapshot.screen_title || current_node?.title || shell.snapshot.runtime.screen_id }}</strong><small>{{ shell.snapshot.runtime.screen_id }}</small></p><p role="status">{{ matching_nodes.length }} matches</p><div v-for="node in matching_nodes" :key="node.path" class="graph-list-item"><button class="graph-open" :aria-current="is_current(node)?'page':undefined" :disabled="jumping||loading" @click="go_to(node.path)">Open preview · {{ screen_label(node) }}<small>{{ node.path }}</small></button><button class="graph-export" :disabled="loading||exporting===node.path" @click="export_yaml(node.path)">{{ exporting===node.path?'Preparing YAML…':`Download YAML for ${node.path}` }}</button><ul v-if="outgoing(node.path).length"><li v-for="edge in outgoing(node.path)" :key="edge.id">{{ edge.label }} → {{ edge.kind==='back'?'Previous screen':edge.to }}<small v-if="edge.conditions.length">Conditional: {{ edge.conditions.join('; ') }}</small></li></ul></div><p v-if="graph && !matching_nodes.length">No matching screens.</p></aside>
   </div>
   <details v-if="graph?.warnings.length" class="graph-warnings"><summary>{{ graph.warnings.length }} graph notes</summary><ul><li v-for="(warning,index) in graph.warnings" :key="index">{{ warning }}</li></ul></details>
  </dialog>
 </div>
</template>
<script setup lang="ts">
import { computed, nextTick, onBeforeUnmount, ref, watch } from 'vue';
import { IconSitemap, IconX } from '@tabler/icons-vue';
import type { InterfaceGraph } from '@smoothie-control/browser-platform';
import { graph_connections, layout_interface_graph, layout_neighbours } from '../interface_graph_layout';
import { use_shell } from '../stores/shell';
const shell=use_shell();const dialog=ref<HTMLDialogElement>();const viewport=ref<HTMLDivElement>();const is_open=ref(false);const graph=ref<InterfaceGraph>();const loading=ref(false);const jumping=ref(false);const exporting=ref('');const error=ref('');const search=ref('');const search_input=ref<HTMLInputElement>();const scale=ref(1);const offset=ref({x:0,y:0});let generation=0;let suspended_closes=0;let drag:{id:number;x:number;y:number;origin_x:number;origin_y:number}|undefined;

const all_routes=ref(false);
const current_node=computed(()=>graph.value?.nodes.find(is_current));
const matching_nodes=computed(()=>graph.value?.nodes.filter(matches)??[]);
const center_path=computed(()=>search.value.trim()?matching_nodes.value[0]?.path:current_node.value?.path??graph.value?.entry_screen);
const positions=computed(()=>{
 const source=graph.value;
 if(!source)return new Map<string,{x:number;y:number}>();
 if(all_routes.value)return layout_interface_graph(source);
 return center_path.value?layout_neighbours(source,center_path.value):new Map<string,{x:number;y:number}>();
});
const visible_nodes=computed(()=>graph.value?.nodes.filter(node=>positions.value.has(node.path))??[]);
const drawable_edges=computed(()=>graph_connections(graph.value?.edges.filter(edge=>
 edge.to && positions.value.has(edge.from) && positions.value.has(edge.to)
 && (all_routes.value || edge.from===center_path.value || edge.to===center_path.value))??[]));
/** Keep the diagram in view when changing between the local and package layouts. */
function toggle_routes():void{
 all_routes.value=!all_routes.value;
 fit_graph();
}
/** Search moves focus without invoking entry actions. */
function focus_match():void {
 const match=matching_nodes.value[0];
 if(!match)return;
 center_node(match);
 dialog.value?.querySelector<HTMLButtonElement>('.graph-open')?.focus();
}
/** An incoming action may name a parameterized destination more precisely than its file. */
const entry_labels=computed(()=>{
 const labels=new Map<string,Set<string>>();
 for(const edge of graph.value?.edges??[]){
  if(!edge.to)continue;
  const names=labels.get(edge.to)??new Set<string>();
  names.add(edge.label.split(' · ')[0]??edge.label);
  labels.set(edge.to,names);
 }
 return labels;
});
/** Show the active heading without pretending to know inactive screens' arguments. */
function screen_label(node:InterfaceGraph['nodes'][number]):string{
 return (is_current(node)&&shell.snapshot?.screen_title)||node.title||node.screen_id;
}
/** Search both the resolved and package names, including incoming button captions. */
function matches(node:InterfaceGraph['nodes'][number]):boolean{
 const query=search.value.trim().toLowerCase();
 if(!query)return true;
 return [node.title,node.screen_id,node.path,screen_label(node),...(entry_labels.value.get(node.path)??[])]
  .some(label=>label.toLowerCase().includes(query));
}
/** Use paths when available; plugin-only screens remain outside the package graph. */
function is_current(node:InterfaceGraph['nodes'][number]):boolean{const runtime=shell.snapshot?.runtime;return runtime?.screen_path!==undefined?runtime.screen_path===node.path:runtime?.screen_id===node.screen_id;}
function outgoing(path:string):InterfaceGraph['edges']{return graph.value?.edges.filter(edge=>edge.from===path)??[];}
/** Open a native modal so keyboard focus, Escape and background inertness are owned by the browser. */
async function open_graph():Promise<void>{is_open.value=true;if(!shell.snapshot?.alarm_active)dialog.value?.showModal();await load_graph();}
function on_dialog_close():void{if(suspended_closes>0){suspended_closes--;return;}is_open.value=false;}
watch([dialog,()=>shell.snapshot?.alarm_active],([element,alarm])=>{if(!element)return;if(alarm&&element.open){suspended_closes++;element.close();}else if(!alarm&&is_open.value&&!element.open)element.showModal();},{flush:'post'});
/** Keep focus in the dialog while the retry button is removed. */
async function retry_graph():Promise<void>{
 search_input.value?.focus({preventScroll:true});
 await load_graph();
}
/** Ignore late package reads after selection changes or component disposal. */
async function load_graph():Promise<void>{const application=shell.application;if(!application)return;const request=++generation;loading.value=true;error.value='';graph.value=undefined;try{const result=await application.get_interface_graph();if(request!==generation)return;if(!result.ok){error.value=result.error.message;return;}graph.value=result.value;await nextTick();fit_graph();}catch{if(request===generation)error.value='Unable to read the selected interface graph.';}finally{if(request===generation)loading.value=false;}}
function close_backdrop(event:MouseEvent):void{const element=dialog.value;if(element && event.target===element)element.close();}
/** Navigate through the host boundary while retaining the graph for further exploration. */
function go_to(path:string):void{const application=shell.application;const current_graph=graph.value;if(!application||!current_graph||jumping.value)return;jumping.value=true;error.value='';try{const result=application.navigate_interface_screen(path,current_graph.interface_id,'push');if(!result.ok)error.value=result.error.message;}finally{jumping.value=false;}}
/** Export only the active interface's stored authored YAML through a normal browser download. */
async function export_yaml(path:string):Promise<void>{const application=shell.application;const current_graph=graph.value;if(!application||!current_graph||exporting.value)return;exporting.value=path;error.value='';try{const result=await application.read_interface_screen_yaml(path,current_graph.interface_id);if(!result.ok){error.value=result.error.message;return;}const blob=new Blob([result.value.slice().buffer as ArrayBuffer],{type:'application/yaml'});const url=URL.createObjectURL(blob);const anchor=document.createElement('a');anchor.href=url;anchor.download=path.split('/').at(-1)||'screen.yaml';anchor.hidden=true;document.body.append(anchor);anchor.click();anchor.remove();window.setTimeout(()=>URL.revokeObjectURL(url),1000);}catch{error.value='Unable to export the selected screen YAML.';}finally{exporting.value='';}}
let minimum_scale=.08;
function fit_graph():void{
 const box=viewport.value;
 if(!box||!box.clientWidth||!box.clientHeight||!positions.value.size)return;
 const points=[...positions.value.values()];
 const width=Math.max(...points.map(p=>p.x))+276;
 const height=Math.max(...points.map(p=>p.y))+126;
 scale.value=Math.min(1.2,box.clientWidth/width,box.clientHeight/height);
 minimum_scale=Math.min(.08,scale.value);
 offset.value={x:(box.clientWidth-width*scale.value)/2,y:(box.clientHeight-height*scale.value)/2};
}
/** Wait for the search layout to reset before centring the current screen. */
async function focus_current():Promise<void>{
 search.value='';
 await nextTick();
 center_node(current_node.value);
}
/** Center one authored node in the graph viewport. */
function center_node(node:InterfaceGraph['nodes'][number]|undefined):void{const point=node?positions.value.get(node.path):undefined;const box=viewport.value;if(!point||!box)return;scale.value=1;offset.value={x:box.clientWidth/2-point.x-118,y:box.clientHeight/2-point.y-43};}
/** Keep the point under the cursor stationary during wheel or toolbar zoom. */
function zoom_at(factor:number,x=viewport.value?.clientWidth ? viewport.value.clientWidth/2:0,y=viewport.value?.clientHeight ? viewport.value.clientHeight/2:0):void{const next=Math.max(minimum_scale,Math.min(2.5,scale.value*factor));const ratio=next/scale.value;offset.value={x:x-(x-offset.value.x)*ratio,y:y-(y-offset.value.y)*ratio};scale.value=next;}
function wheel_zoom(event:WheelEvent):void{const rect=viewport.value?.getBoundingClientRect();if(rect)zoom_at(event.deltaY>0?.9:1.1,event.clientX-rect.left,event.clientY-rect.top);}
function start_pan(event:PointerEvent):void{if(event.button!==0)return;drag={id:event.pointerId,x:event.clientX,y:event.clientY,origin_x:offset.value.x,origin_y:offset.value.y};viewport.value?.setPointerCapture(event.pointerId);}
function move_pan(event:PointerEvent):void{if(drag?.id!==event.pointerId)return;offset.value={x:drag.origin_x+event.clientX-drag.x,y:drag.origin_y+event.clientY-drag.y};}
function end_pan(event:PointerEvent):void{if(drag?.id===event.pointerId)drag=undefined;}
function edge_path(from:string,to:string):string{
 const a=positions.value.get(from)!;
 const b=positions.value.get(to)!;
 if(a.x>b.x)return `M ${a.x} ${a.y+65} C ${a.x-40} ${a.y+65}, ${b.x+276} ${b.y+65}, ${b.x+236} ${b.y+65}`;
 if(from===to)return `M ${a.x+180} ${a.y} C ${a.x+300} ${a.y-50}, ${a.x+300} ${a.y+100}, ${a.x+236} ${a.y+60}`;return `M ${a.x+236} ${a.y+43} C ${a.x+275} ${a.y+43}, ${b.x-40} ${b.y+43}, ${b.x} ${b.y+43}`;}
function edge_label(from:string,to:string):{x:number;y:number}{const a=positions.value.get(from)!;const b=positions.value.get(to)!;return {x:(a.x+236+b.x)/2,y:(a.y+b.y)/2+(a.x>b.x?82:34)};}
// Reframe on a new match, without undoing manual pan and zoom on telemetry updates.
watch(center_path,()=>{if(is_open.value && !all_routes.value)fit_graph();});
watch([()=>shell.snapshot?.selected_interface_id,()=>shell.snapshot?.runtime.interface_id,()=>shell.snapshot?.phase,()=>shell.snapshot?.content_generation],([selected,runtime_interface,phase])=>{if(!is_open.value)return;if(selected && selected===runtime_interface && phase==='ready'){void load_graph();return;}generation++;graph.value=undefined;loading.value=true;error.value='';});
onBeforeUnmount(()=>{generation++;dialog.value?.close();});
</script>
