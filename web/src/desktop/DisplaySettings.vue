<template>
 <div class="sw-stack">
  <section class="sw-card"><h2><IconDeviceDesktop :size="20" aria-hidden="true"/>Display shape and size</h2>
   <p>The pixel size the interface is laid out for. The window shows it at the scale below.</p>
   <div v-for="group in groups" :key="group" class="preset-group"><h3>{{ group }}</h3>
    <div class="preset-grid"><button v-for="preset in DISPLAY_PRESETS.filter(item=>item.group===group)" :key="preset.id" class="preset" :class="{'is-selected':preset.id===desktop.settings.display_id}" :aria-pressed="preset.id===desktop.settings.display_id" @click="desktop.set({display_id:preset.id})">
     <IconCircle v-if="preset.shape==='round'" :size="18"/><IconSquare v-else :size="18"/><span>{{ preset.label }}</span><small>{{ preset.width }} × {{ preset.height }}</small></button></div>
   </div>
  </section>
  <section v-if="desktop.base_display.shape==='round'" class="sw-card"><h2><IconCircle :size="20" aria-hidden="true"/>Round layout</h2>
   <label class="field">Layout system<select :value="desktop.round_option.id" @change="desktop.set({round_id:($event.target as HTMLSelectElement).value})"><option v-for="option in ROUND_LAYOUTS" :key="option.id" :value="option.id">{{ option.label }}</option></select></label>
   <p>{{ desktop.round_option.detail }}</p>
   <label class="check-field"><input type="checkbox" :checked="desktop.settings.show_floats" :disabled="desktop.round_option.layout.kind==='safe_square'" @change="desktop.set({show_floats:($event.target as HTMLInputElement).checked})">Show the float squares and circle the layout flows around</label>
  </section>
  <section class="sw-card"><h2><IconArrowsMaximize :size="20" aria-hidden="true"/>Window scale</h2>
   <div class="scale-row"><input type="range" min="0.25" max="4" step="0.05" :value="desktop.settings.scale" aria-label="Window scale" @input="desktop.bridge.window.setScale(Number(($event.target as HTMLInputElement).value))"><output>{{ Math.round(desktop.settings.scale*100) }}%</output></div>
   <div class="actions"><button v-for="value in [0.5,1,1.5,2]" :key="value" @click="desktop.bridge.window.setScale(value)">{{ value*100 }}%</button><button @click="desktop.bridge.window.setScale(99)">Fit to screen</button></div>
   <p>Tip: hold Ctrl and scroll over the panel, or press Ctrl + / Ctrl −, to resize. Ctrl 0 resets to 100%.</p>
  </section>
 </div>
</template>
<script setup lang="ts">
import { IconDeviceDesktop, IconCircle, IconSquare, IconArrowsMaximize } from '@tabler/icons-vue';
import { DISPLAY_PRESETS } from '../display_presets';
import { ROUND_LAYOUTS } from '../round_layouts';
import { use_desktop } from './store';
const desktop = use_desktop();
const groups = [...new Set(DISPLAY_PRESETS.map(preset => preset.group))];
</script>
