<template>
 <section class="tool-panel"><h2><IconAdjustments :size="20" aria-hidden="true"/>Appearance and sound</h2>
  <div class="field"><label for="appearance-theme">Theme</label><select id="appearance-theme" :value="settings.theme" @change="set_theme"><option v-for="theme in THEMES" :key="theme.id" :value="theme.id">{{ theme.label }}</option></select></div>
  <label class="field">Language<select :value="language" @change="set_language"><option v-for="item in LANGUAGES" :key="item.id" :value="item.id">{{ item.label }}</option></select></label>
  <label class="field">Density · 0.5 to 2 ×<input v-model.number="density" type="number" min="0.5" max="2" step="0.1" @input="schedule_save"></label>
  <label class="check-field"><input :checked="settings.sound" type="checkbox" @change="set_sound">Sound</label>
  <label class="field">Volume · {{ Math.round(volume * 100) }}%{{ settings.sound ? '' : ' · Muted' }}<input v-model.number="volume" type="number" min="0" max="1" step="0.05" @input="schedule_save"></label>
  <p role="status">{{ shell.snapshot?.saving ? 'Saving preferences…' : save_error ? 'Preferences not saved: ' + save_error : 'Preferences save automatically' }}</p>
 </section>
</template>
<script setup lang="ts">
import { computed, ref, watch, onBeforeUnmount } from 'vue';
import { IconAdjustments } from '@tabler/icons-vue';
import { DEFAULT_SETTINGS, type BrowserSettings } from '@smoothie-control/browser-platform';
import { LANGUAGE_KEY, LANGUAGES, read_theme } from '../application';
import { THEMES } from '../desktop/themes';
import { use_shell } from '../stores/shell';
const shell=use_shell();const settings=computed(()=>shell.snapshot?.settings??DEFAULT_SETTINGS);const density=ref(settings.value.density);const volume=ref(settings.value.volume);const save_error=ref<string>();let timer:ReturnType<typeof setTimeout>|undefined;
const language=window.localStorage.getItem(LANGUAGE_KEY)??'';
function set_language(event:Event):void{window.localStorage.setItem(LANGUAGE_KEY,(event.target as HTMLSelectElement).value);window.location.reload();}
// Restore persisted fields; this watcher synchronizes external I/O state, not derived state.
watch(()=>shell.snapshot?.settings,value=>{if(value&&timer===undefined){density.value=value.density;volume.value=value.volume;}});
async function save(theme?:BrowserSettings['theme'],sound?:boolean):Promise<void>{if(!shell.application)return;const name=theme??settings.value.theme;const decoded=read_theme(name);if(!decoded.ok){save_error.value=decoded.error.message;return;}const result=await shell.perform(()=>shell.application!.update_settings({theme:name,density:density.value,sound:sound??settings.value.sound,volume:volume.value},decoded.value));save_error.value=result&&!result.ok?result.error.message:undefined;}
function schedule_save():void{if(timer!==undefined)clearTimeout(timer);timer=setTimeout(()=>{timer=undefined;void save().catch(()=>{save_error.value='Save failed.';});},600);}
function set_theme(event:Event):void{void save((event.target as HTMLSelectElement).value as BrowserSettings['theme']).catch(()=>{save_error.value='Save failed.';});}
async function set_sound(event:Event):Promise<void>{const enabled=(event.target as HTMLInputElement).checked;if(enabled&&shell.application){const unlocked=await shell.application.unlock_audio();if(!unlocked.ok){save_error.value=unlocked.error.message;return;}}await save(undefined,enabled);}
async function flush():Promise<void>{if(timer===undefined)return;clearTimeout(timer);timer=undefined;await save();}
const unregister_flush=shell.register_flush(flush);
onBeforeUnmount(()=>{unregister_flush();void flush().catch(()=>{save_error.value='Final preference save failed.';});});
</script>
