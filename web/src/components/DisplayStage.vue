<template>
 <section class="display-stage" :class="{'actual-size':!fit}" ref="stage" aria-label="Display preview">
  <div class="stage-caption"><span>{{ display.label }}</span><span>{{ display.width }} × {{ display.height }}<span v-if="display.shape==='round'"> · round</span></span></div>
  <div class="device-placement" :style="{width:`${display.width*scale}px`,height:`${display.height*scale}px`}">
   <div class="device-frame" :class="{'is-round':display.shape==='round'}" :style="{width:`${display.width}px`,height:`${display.height}px`,transform:`scale(${scale})`}">
    <RuntimeSurface :display="display"/>
    <div v-if="!shell.snapshot?.selected_interface_id" class="device-empty"><p v-if="shell.snapshot?.phase==='importing'" role="status">Loading panel…</p><template v-else><span class="empty-mark">S</span><h2>Your panel, any display.</h2><p>Open the printer demo to explore.</p><button @click="$emit('load-demo')">Open printer demo</button></template></div>
   </div>
    <svg v-if="showFloats && geometry" class="float-overlay" :style="{width:`${display.width*scale}px`,height:`${display.height*scale}px`}" :viewBox="`0 0 ${display.width} ${display.height}`" aria-hidden="true"><circle :cx="geometry.cx" :cy="geometry.cy" :r="geometry.radius"/><rect v-for="(f,index) in geometry.floats" :key="index" :x="f.x" :y="f.y" :width="f.width" :height="f.height"/></svg>
  </div>
  <div class="stage-footer"><span>{{ shell.snapshot?.phase==='importing' ? 'Loading panel…' : shell.snapshot?.selected_interface_id ? 'Interactive preview' : 'No panel loaded' }}</span><span>{{ Math.round(scale*100) }}% <span v-if="fit">fit to workspace</span><span v-else>actual size</span></span></div>
 </section>
</template>
<script setup lang="ts">
import {ref,computed,onMounted,onBeforeUnmount} from 'vue';
import {round_geometry} from '@smoothie-control/core';
import RuntimeSurface from './RuntimeSurface.vue';
import {use_shell} from '../stores/shell';
import type {DisplayPreset} from '../display_presets';
const props=defineProps<{display:DisplayPreset;fit:boolean;showFloats?:boolean}>();const geometry=computed(()=>props.display.shape==='round'&&props.display.round_layout&&props.display.round_layout.kind!=='safe_square'?round_geometry({width:props.display.width,height:props.display.height,safe_insets:{top:0,right:0,bottom:0,left:0}},props.display.round_layout):undefined);defineEmits<{(event:'load-demo'):void}>();const shell=use_shell();
const stage=ref<HTMLElement>();const width=ref(900);const height=ref(650);let observer:ResizeObserver|undefined;
// ResizeObserver reports the content box: CSS padding already reserves captions.
// Leave only the physical bezel clearance inside that box.
const scale=computed(()=>props.fit?Math.max(.05,Math.min((width.value-24)/props.display.width,(height.value-24)/props.display.height,1.5)):1);
onMounted(()=>{if(!stage.value)return;observer=new ResizeObserver(entries=>{const entry=entries[0];if(entry){width.value=entry.contentRect.width;height.value=entry.contentRect.height;}});observer.observe(stage.value);});onBeforeUnmount(()=>observer?.disconnect());
</script>
