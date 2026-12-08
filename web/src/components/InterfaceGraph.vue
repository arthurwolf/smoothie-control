<template>
 <div class="interface-graph-launch">
  <button class="quiet-button" :disabled="!shell.snapshot?.selected_interface_id" @click="open_graph"><IconSitemap :size="17"/>Screen graph</button>
  <dialog ref="dialog" class="interface-graph-dialog" aria-labelledby="interface-graph-title" @click="close_backdrop" @close="is_open=false">
   <header class="graph-header"><div><h2 id="interface-graph-title">Interface screen graph</h2><p>{{ graph?.package_id ?? 'Selected interface' }} · {{ graph?.nodes.length ?? 0 }} screens</p></div><button class="icon-button" aria-label="Close screen graph" @click="dialog?.close()"><IconX :size="20"/></button></header>
   <div class="graph-toolbar"><input ref="search_input" v-model="search" type="search" aria-label="Find a screen" placeholder="Find a screen…" autofocus/><button @click="fit_graph">Fit all</button><button @click="focus_current">Current screen</button><button aria-label="Zoom out" @click="zoom_at(.8)">−</button><span>{{ Math.round(scale*100) }}%</span><button aria-label="Zoom in" @click="zoom_at(1.25)">+</button></div>
   <p class="graph-help">Drag the background to pan. Select a screen to open it in the preview. Opening runs its normal entry actions. Conditional routes are shown dashed; Back follows navigation history. Download YAML saves the integrity-checked authored bytes as a browser download; the browser cannot write to the source folder.</p>
   <p v-if="loading" role="status">Reading interface screens…</p><p v-if="error" role="alert" class="notice error">{{ error }} <button @click="retry_graph">Retry graph</button></p>
   <p v-if="shell.snapshot?.runtime.last_error" role="alert" class="notice error">Runtime: {{ shell.snapshot.runtime.last_error.message }}</p>
   <div class="graph-body">
    <div ref="viewport" class="graph-viewport" @pointerdown="start_pan" @pointermove="move_pan" @pointerup="end_pan" @pointercancel="end_pan" @wheel.prevent="wheel_zoom">
     <svg width="100%" height="100%" role="group" aria-label="Screen navigation map">
      <defs><marker id="screen-graph-arrow" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse"><path d="M 0 0 L 10 5 L 0 10 z" fill="currentColor"/></marker></defs>
      <g :transform="`translate(${offset.x} ${offset.y}) scale(${scale})`">
       <g v-for="edge in drawable_edges" :key="edge.id" class="graph-edge" :class="{'is-conditional':edge.conditions.length>0}"><path :d="edge_path(edge.from,edge.to!)" marker-end="url(#screen-graph-arrow)"/><title>{{ edge.label }}{{ edge.conditions.length ? ' · '+edge.conditions.join(' · ') : '' }}</title><text :x="edge_label(edge.from,edge.to!).x" :y="edge_label(edge.from,edge.to!).y">{{ edge.label.slice(0,30) }}</text></g>
       <foreignObject v-for="node in graph?.nodes ?? []" :key="node.path" :x="positions.get(node.path)?.x ?? 0" :y="positions.get(node.path)?.y ?? 0" width="236" height="86">
        <button class="graph-node" tabindex="-1" :class="{'is-current':is_current(node),'is-dimmed':!matches(node)}" :aria-current="is_current(node)?'page':undefined" :disabled="jumping || loading" :title="node.path" @pointerdown.stop @click="go_to(node.path)"><span class="graph-node-status">{{ is_current(node)?'CURRENT SCREEN':node.path===graph?.entry_screen?'ENTRY SCREEN':'SCREEN' }}</span><strong>{{ node.title || node.screen_id }}</strong><small>{{ node.path }}</small></button>
       </foreignObject>
      </g>
     </svg>
     <p v-if="graph && !graph.nodes.length" class="graph-empty">No authored screens were found in this package.</p>
    </div>
    <aside class="graph-screen-list" aria-label="Screens and routes"><p v-if="shell.snapshot?.runtime.screen_id">Current: <strong>{{ shell.snapshot.runtime.screen_id }}</strong></p><div v-for="node in matching_nodes" :key="node.path" class="graph-list-item"><button :aria-current="is_current(node)?'page':undefined" :disabled="jumping||loading" @click="go_to(node.path)">{{ node.title || node.screen_id }}<small>{{ node.path }}</small></button><button class="graph-export" :disabled="loading||exporting===node.path" @click="export_yaml(node.path)">{{ exporting===node.path?'Preparing YAML…':`Download YAML for ${node.path}` }}</button><ul v-if="outgoing(node.path).length"><li v-for="edge in outgoing(node.path)" :key="edge.id">{{ edge.label }} → {{ edge.kind==='back'?'Previous screen':edge.to }}<small v-if="edge.conditions.length">Conditional: {{ edge.conditions.join('; ') }}</small></li></ul></div><p v-if="graph && !matching_nodes.length">No matching screens.</p></aside>
   </div>
   <details v-if="graph?.warnings.length" class="graph-warnings"><summary>{{ graph.warnings.length }} graph notes</summary><ul><li v-for="(warning,index) in graph.warnings" :key="index">{{ warning }}</li></ul></details>
  </dialog>
 </div>
</template>
<script setup lang="ts">
import { computed, nextTick, onBeforeUnmount, ref, watch } from 'vue';
import { IconSitemap, IconX } from '@tabler/icons-vue';
import type { InterfaceGraph } from '@smoothie-control/browser-platform';
import { layout_interface_graph } from '../interface_graph_layout';
import { use_shell } from '../stores/shell';
const shell=use_shell();const dialog=ref<HTMLDialogElement>();const viewport=ref<HTMLDivElement>();const is_open=ref(false);const graph=ref<InterfaceGraph>();const loading=ref(false);const jumping=ref(false);const exporting=ref('');const error=ref('');const search=ref('');const search_input=ref<HTMLInputElement>();const scale=ref(1);const offset=ref({x:0,y:0});let generation=0;let drag:{id:number;x:number;y:number;origin_x:number;origin_y:number}|undefined;
const positions=computed(()=>graph.value?layout_interface_graph(graph.value):new Map<string,{x:number;y:number}>());
const drawable_edges=computed(()=>graph.value?.edges.filter(edge=>edge.to && positions.value.has(edge.from) && positions.value.has(edge.to))??[]);
const matching_nodes=computed(()=>graph.value?.nodes.filter(matches)??[]);
/** Match both authored titles and package paths without removing route context. */
function matches(node:InterfaceGraph['nodes'][number]):boolean{return `${node.title} ${node.screen_id} ${node.path}`.toLowerCase().includes(search.value.trim().toLowerCase());}
/** Use paths when available; plugin-only screens remain outside the package graph. */
function is_current(node:InterfaceGraph['nodes'][number]):boolean{const runtime=shell.snapshot?.runtime;return runtime?.screen_path!==undefined?runtime.screen_path===node.path:runtime?.screen_id===node.screen_id;}
function outgoing(path:string):InterfaceGraph['edges']{return graph.value?.edges.filter(edge=>edge.from===path)??[];}
/** Open a native modal so keyboard focus, Escape and background inertness are owned by the browser. */
async function open_graph():Promise<void>{dialog.value?.showModal();is_open.value=true;await load_graph();}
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
function focus_current():void{const node=graph.value?.nodes.find(is_current);const point=node?positions.value.get(node.path):undefined;const box=viewport.value;if(!point||!box)return;scale.value=1;offset.value={x:box.clientWidth/2-point.x-118,y:box.clientHeight/2-point.y-43};}
/** Keep the point under the cursor stationary during wheel or toolbar zoom. */
function zoom_at(factor:number,x=viewport.value?.clientWidth ? viewport.value.clientWidth/2:0,y=viewport.value?.clientHeight ? viewport.value.clientHeight/2:0):void{const next=Math.max(minimum_scale,Math.min(2.5,scale.value*factor));const ratio=next/scale.value;offset.value={x:x-(x-offset.value.x)*ratio,y:y-(y-offset.value.y)*ratio};scale.value=next;}
function wheel_zoom(event:WheelEvent):void{const rect=viewport.value?.getBoundingClientRect();if(rect)zoom_at(event.deltaY>0?.9:1.1,event.clientX-rect.left,event.clientY-rect.top);}
function start_pan(event:PointerEvent):void{if(event.button!==0)return;drag={id:event.pointerId,x:event.clientX,y:event.clientY,origin_x:offset.value.x,origin_y:offset.value.y};viewport.value?.setPointerCapture(event.pointerId);}
function move_pan(event:PointerEvent):void{if(drag?.id!==event.pointerId)return;offset.value={x:drag.origin_x+event.clientX-drag.x,y:drag.origin_y+event.clientY-drag.y};}
function end_pan(event:PointerEvent):void{if(drag?.id===event.pointerId)drag=undefined;}
function edge_path(from:string,to:string):string{const a=positions.value.get(from)!;const b=positions.value.get(to)!;if(from===to)return `M ${a.x+180} ${a.y} C ${a.x+300} ${a.y-50}, ${a.x+300} ${a.y+100}, ${a.x+236} ${a.y+60}`;return `M ${a.x+236} ${a.y+43} C ${a.x+275} ${a.y+43}, ${b.x-40} ${b.y+43}, ${b.x} ${b.y+43}`;}
function edge_label(from:string,to:string):{x:number;y:number}{const a=positions.value.get(from)!;const b=positions.value.get(to)!;return {x:(a.x+236+b.x)/2,y:(a.y+b.y)/2+34};}
watch([()=>shell.snapshot?.selected_interface_id,()=>shell.snapshot?.runtime.interface_id,()=>shell.snapshot?.phase,()=>shell.snapshot?.content_generation],([selected,runtime_interface,phase])=>{if(!is_open.value)return;if(selected && selected===runtime_interface && phase==='ready'){void load_graph();return;}generation++;graph.value=undefined;loading.value=true;error.value='';});
onBeforeUnmount(()=>{generation++;dialog.value?.close();});
</script>
