<template>
 <main class="host-shell" :data-theme="shell.snapshot?.settings.theme ?? 'material-dark'">
  <header class="host-header"><div><p class="eyebrow">Configurable machine interface</p><h1>Smoothie Control</h1></div><span class="connection-status">{{ shell.snapshot?.machine?.connection_state ?? 'Disconnected' }}</span></header>
  <p v-if="construction_error" role="alert" class="notice error">{{ construction_error }}</p>
  <p v-if="shell.error || shell.snapshot?.error" role="alert" class="notice error">{{ shell.error ?? shell.snapshot?.error?.message }}</p>
  <p v-if="shell.message" role="status" class="notice">{{ shell.message }}</p>
  <p v-if="shell.snapshot?.prior_outcome_unknown" role="alert" class="notice">The previous page session may have ended with a command in flight. Reconcile the machine state before continuing.</p>
  <p v-if="storage_blocked" role="alert" class="notice">Browser storage is waiting for another tab to close its database connection. Close other Smoothie Control tabs, then retry storage.</p>
  <div v-if="shell.application" class="host-workspace">
   <aside class="host-tools" aria-label="Platform setup"><PackagePicker/><ConnectionSetup/><AppearanceSettings/><DiagnosticsView/></aside>
   <section class="content-region" aria-label="Selected interface">
    <div v-if="!shell.snapshot?.selected_revision" class="empty-content"><h2>Select an interface package</h2><p>Choose package files to load their entry screen. Product navigation is supplied by the selected content.</p><p v-if="shell.snapshot?.pending_revision">A stored package is available for explicit selection in Package setup.</p></div>
    <RuntimeSurface/>
   </section>
  </div>
 </main>
</template>
<script setup lang="ts">
import { ref, watch, onMounted, onBeforeUnmount } from 'vue';
import { make_application } from './application';
import { use_shell } from './stores/shell';
import PackagePicker from './components/PackagePicker.vue';
import ConnectionSetup from './components/ConnectionSetup.vue';
import AppearanceSettings from './components/AppearanceSettings.vue';
import DiagnosticsView from './components/DiagnosticsView.vue';
import RuntimeSurface from './components/RuntimeSurface.vue';
const shell=use_shell();const construction_error=ref<string>();const storage_blocked=ref(false);
watch(()=>shell.snapshot?.settings.theme,theme=>{if(theme)document.documentElement.dataset.theme=theme;});
const blocked=():void=>{storage_blocked.value=true;};
onMounted(()=>{window.addEventListener('smoothie-storage-blocked',blocked);const created=make_application();if(!created.ok){construction_error.value=created.error.message;return;}shell.attach(created.value);void shell.perform(()=>created.value.recover_storage()).catch(()=>undefined);});
onBeforeUnmount(()=>{window.removeEventListener('smoothie-storage-blocked',blocked);const application=shell.application;void shell.flush_preferences().finally(()=>{shell.detach();return application?.dispose();}).catch(()=>undefined);});
</script>
