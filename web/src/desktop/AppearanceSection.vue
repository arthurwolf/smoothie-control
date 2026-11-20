<template>
 <div class="sw-stack">
  <section class="sw-card"><h2><IconPalette :size="20" aria-hidden="true"/>Panel style</h2>
   <div class="theme-cards"><button v-for="theme in THEMES" :key="theme.id" class="theme-card" :data-style="theme.id" :class="{'is-selected':current===theme.id}" :aria-pressed="current===theme.id" @click="choose(theme.id)"><span class="theme-swatch"/><strong>{{ theme.label }}</strong><small>{{ theme.detail }}</small></button></div>
  </section>
  <AppearanceSettings/>
 </div>
</template>
<script setup lang="ts">
import { computed } from 'vue';
import { IconPalette } from '@tabler/icons-vue';
import type { BrowserSettings } from '@smoothie-control/browser-platform';
import { read_theme } from '../application';
import { use_shell } from '../stores/shell';
import AppearanceSettings from '../components/AppearanceSettings.vue';
import { THEMES } from './themes';
const shell = use_shell();
const current = computed(() => shell.snapshot?.settings.theme);
async function choose(id: BrowserSettings['theme']): Promise<void> {
 const settings = shell.snapshot?.settings; if (!settings || !shell.application) return;
 const theme = read_theme(id); if (!theme.ok) { shell.error = theme.error.message; return; }
 await shell.perform(() => shell.application!.update_settings({ ...settings, theme: id }, theme.value));
}
</script>
