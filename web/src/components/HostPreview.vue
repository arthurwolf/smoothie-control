<template>
 <section class="host-preview" aria-label="Simulated Wi-Fi, settings and live data (preview only)">
  <button class="host-preview-toggle" :aria-expanded="is_open" @click="is_open=!is_open"><IconWifi :size="18"/>Wi-Fi, settings & live data<span>PREVIEW-ONLY simulation</span><IconChevronDown :size="16" :class="{open:is_open}"/></button>
  <div v-if="is_open" class="host-preview-body">
   <dl class="host-preview-state">
    <div><dt>Network</dt><dd data-testid="host-preview-network">{{ network_text }}</dd></div>
    <div><dt>Internet</dt><dd>{{ internet_text }}</dd></div>
    <div><dt>Live data</dt><dd>{{ live_text }}</dd></div>
    <div><dt>Saved settings</dt><dd>{{ storage_text }}</dd></div>
   </dl>
   <p class="host-preview-explanation">Wi-Fi activity is simulated. When browser storage is available, it saves preview settings, including any Wi-Fi password you enter, in plain text.</p>
   <fieldset class="host-preview-override">
    <legend>Force a simulated network condition</legend>
    <label v-for="choice in choices" :key="choice.id"><input type="radio" name="host-preview-override" :value="choice.id" :checked="override===choice.id" @change="choose(choice.id)"/><span>{{ choice.label }}</span><small>{{ choice.hint }}</small></label>
   </fieldset>
   <div class="host-preview-actions"><button @click="reset"><IconRestore :size="16"/>Reset simulated settings</button></div>
  </div>
 </section>
</template>
<script setup lang="ts">
import { computed, ref } from 'vue';
import { IconWifi, IconChevronDown, IconRestore } from '@tabler/icons-vue';
import { type NetworkOverride } from '@smoothie-control/browser-platform';
import { use_shell } from '../stores/shell';
const shell=use_shell();const is_open=ref(false);
const choices:readonly {id:NetworkOverride;label:string;hint:string}[]=[
 {id:'auto',label:'Normal',hint:'Connects, then reports internet online'},
 {id:'offline',label:'Internet offline',hint:'Connected, but the internet check fails'},
 {id:'failed',label:'Connection fails',hint:'The connection attempt reports an error'},
];
const preview=computed(()=>shell.snapshot?.host_preview);
const override=computed<NetworkOverride>(()=>preview.value?.network_override??'auto');
const network_text = computed(() => {
 const network = preview.value?.network;
 if (!network) return 'Starting';
 const ssid = network.ssid ? ` (${String(network.ssid)})` : '';
 switch (network.state) {
  case 'connected': return `Connected${ssid}, ${String(network.ip)}`;
  case 'connecting': return `Connecting${ssid}...`;
  case 'disconnected': return `Disconnected${ssid}`;
  case 'failed': return `Failed${ssid}: ${String(network.error ?? '')}`;
  case 'no_credentials': return 'No network chosen';
  case 'off': return 'Wi-Fi off';
  default: return 'Network status unknown';
 }
});
const internet_text=computed(()=>String(preview.value?.network?.internet??'unknown'));
const live_text=computed(()=>{const state=preview.value;if(!state)return 'Starting';if(state.live_source==='open-notify')return 'Real data from open-notify.org';if(state.live_source==='preview-mock')return 'MOCK data (simulated orbit; open-notify.org not reachable from this page)';return 'Idle (needs internet and Live data on)';});
const storage_text=computed(()=>preview.value?.storage_available?'Persisted in this browser':'Not persisted (browser storage unavailable)');
function choose(next:NetworkOverride):void {const result=shell.application?.set_network_override(next);if(result&&!result.ok)shell.error=result.error.message;}
function reset():void {const result=shell.application?.reset_preview_settings();if(result&&!result.ok)shell.error=result.error.message;}
</script>
<style scoped>
.host-preview-explanation { margin-bottom: 12px; }
.host-preview{margin:0 0 12px;border:1px solid var(--border);border-radius:12px;background:var(--surface);color:inherit}.host-preview-toggle{display:flex;align-items:center;gap:9px;width:100%;padding:12px 16px;background:transparent;border:0;color:inherit;text-align:left;cursor:pointer}.host-preview-toggle span{margin-left:auto;font-size:12px;opacity:.75}.host-preview-toggle .open{transform:rotate(180deg)}.host-preview-body{padding:4px 16px 16px}.host-preview p{font-size:13px;line-height:1.5;opacity:.85}.host-preview-state{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:8px;margin:12px 0}.host-preview-state div{padding:9px;border:1px solid var(--border);border-radius:7px}.host-preview-state dt{font-size:11px;opacity:.65}.host-preview-state dd{margin:2px 0 0;font-size:13px;overflow-wrap:anywhere}.host-preview-override{border:1px solid var(--border);border-radius:7px;padding:8px 12px;margin:0 0 12px}.host-preview-override legend{font-size:12px;padding:0 6px}.host-preview-override label{display:grid;grid-template-columns:20px 1fr;gap:2px 8px;padding:6px 0}.host-preview-override small{grid-column:2;font-size:11px;opacity:.65}.host-preview-actions button{display:inline-flex;align-items:center;gap:6px;border:1px solid var(--border);border-radius:7px;background:transparent;color:inherit;padding:8px 12px;cursor:pointer}@media(max-width:600px){.host-preview{margin:0 0 10px}.host-preview-toggle span{font-size:10px}}
</style>
