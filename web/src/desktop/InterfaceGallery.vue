<template>
 <section class="gallery" aria-label="Interfaces">
  <button v-for="item in items" :key="item.id" class="gallery-card" :class="{'is-selected':item.id===selected}" :aria-pressed="item.id===selected" :disabled="busy" @click="choose(item.id)">
   <span class="gallery-check" aria-hidden="true"><IconCheck v-if="item.id===selected" :size="15"/></span>
   <strong>{{ item.label }}</strong>
   <span class="gallery-detail">{{ item.detail }}</span>
  </button>
 </section>
</template>
<script setup lang="ts">
import { computed } from 'vue';
import { IconCheck } from '@tabler/icons-vue';
import { INTERFACE_SETS } from '../interface_sets';
import { use_desktop } from './store';
import { use_shell } from '../stores/shell';

const desktop = use_desktop();
const shell = use_shell();
const items = [{ id: 'demo', label: 'Printer demo', detail: 'The original illustrative 3D-printer panel.' }, ...INTERFACE_SETS.map(family => ({ id: family.id, label: family.label, detail: family.detail }))];
const selected = computed(() => desktop.settings.interface_id);
const busy = computed(() => shell.snapshot?.phase === 'importing');
function choose(id: string): void { desktop.set({ interface_id: id }); }
</script>
