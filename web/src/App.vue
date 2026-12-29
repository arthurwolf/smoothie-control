<template>
 <main class="host-shell" :class="{'is-embed':embed!==undefined,'reduce-motion':reduced_motion}" :data-theme="shell.snapshot?.settings.theme ?? 'material-dark'">
  <header v-if="!embed" class="host-header">
   <a class="brand" :href="shell.application ? '#workspace' : undefined" :aria-label="shell.application ? 'Smoothie Control workspace' : undefined"><span class="brand-symbol" aria-hidden="true"><IconLayersIntersect :size="23"/></span><span>Smoothie<span class="brand-secondary">Control</span></span></a>
   <div v-if="shell.application" class="header-actions"><button class="connection-status" aria-controls="platform-setup" :aria-expanded="setup_open" @click="open_connection"><span class="status-dot"/>{{ connection_label }}</button><button :disabled="shell.snapshot?.phase==='importing'" class="quiet-button" @click="load_demo"><IconPlayerPlay :size="16" aria-hidden="true"/><span>Printer demo</span></button><button class="setup-toggle" aria-label="Setup" :aria-expanded="setup_open" aria-controls="platform-setup" @click="setup_open=!setup_open"><IconSettings :size="18"/>Setup</button></div>
  </header>
  <section v-if="shell.application && !embed" class="preview-toolbar" aria-label="Preview controls">
   <div class="display-control"><IconCircle v-if="display.shape==='round'" :size="19"/><IconSquare v-else :size="19"/><label for="display-preset" class="sr-only">Display size</label><select id="display-preset" v-model="display_id"><optgroup v-for="group in groups" :key="group" :label="group"><option v-for="preset in DISPLAY_PRESETS.filter(item=>item.group===group)" :key="preset.id" :value="preset.id">{{ preset.label }} · {{ preset.width }} × {{ preset.height }}</option></optgroup></select></div>
   <button class="customize-preview" type="button" aria-controls="preview-options" :aria-expanded="customizing" @click="customizing=!customizing">Customize</button>
   <div id="preview-options" :class="{'is-expanded':customizing}">
   <div v-if="display.shape==='round'" class="round-layout-control" role="group" aria-label="Round layout system"><button class="icon-button" aria-label="Previous round layout" @click="step_round(-1)"><IconChevronLeft :size="16"/></button><label for="round-layout" class="sr-only">Round layout system</label><select id="round-layout" v-model="round_id" :title="round_option.detail"><option v-for="option in ROUND_LAYOUTS" :key="option.id" :value="option.id">{{ option.label }}</option></select><button class="icon-button" aria-label="Next round layout" @click="step_round(1)"><IconChevronRight :size="16"/></button><button :aria-pressed="show_floats" :disabled="round_option.layout.kind==='safe_square'" title="Show the float squares / circle the layout flows around" @click="show_floats=!show_floats"><IconSquaresDiagonal :size="16"/>Floats</button></div>
   <div class="theme-switch" role="group" aria-label="Panel style"><button v-for="theme in themes" :key="theme.id" :data-style="theme.id" :aria-pressed="shell.snapshot?.settings.theme===theme.id" @click="set_theme(theme.id)"><span class="theme-swatch"/>{{ theme.label }}</button></div>
   </div>
   <div class="zoom-switch" role="group" aria-label="Preview scale"><button :aria-pressed="fit" title="Fit and reveal the panel" @click="fit_panel"><IconFocus2 :size="16"/>Fit</button><button :aria-pressed="!fit" @click="fit=false"><IconMaximize :size="16"/>100%</button></div>
  </section>
  <InterfacePicker v-if="shell.application && !embed"/>
  <section v-if="construction_error" class="notice error" aria-label="Startup failure">
   <p role="alert"><strong>Smoothie Control could not start.</strong> {{ construction_error }}</p>
   <button type="button" class="icon-button startup-reload" @click="reload_page">Reload page</button>
  </section>
  <div v-if="embed && !embed.allow_control" class="access-mode" role="status">{{ embed.allow_console ? 'Panel controls disabled · console enabled' : 'Read only · host lock' }}</div>
  <div class="workspace-feedback">
   <p v-if="shell.error || shell.current_error" role="alert" class="notice error">{{ shell.error ?? shell.current_error?.message }}
    <button class="icon-button" aria-label="Dismiss message" @click="dismiss_error"><IconX :size="16"/></button>
   </p>
  <p v-if="shell.message" role="status" class="notice">{{ shell.message }}</p>
  <p v-if="shell.snapshot?.prior_outcome_unknown" role="alert" class="notice">The previous page session may have ended with a command in flight. Reconcile the machine state before continuing.</p>
  <p v-if="shell.storage_blocked" role="alert" class="notice">Browser storage is waiting for another tab. Close other Smoothie Control tabs, then retry storage.</p>
  </div>
  <div v-if="shell.application" id="workspace" class="host-workspace" :class="{'setup-is-open':setup_open}">
   <DisplayStage :display="display" :fit="fit" :show-floats="show_floats && display.shape==='round'" @load-demo="load_demo"/>
   <aside v-show="setup_open" id="platform-setup" tabindex="-1" ref="setup_panel" class="host-tools" data-panel-keyboard="local" aria-label="Platform setup"><div class="inspector-heading"><div><h2>Platform setup</h2><p>Connection, packages and preferences</p></div><button class="icon-button" aria-label="Close setup" @click="close_setup"><IconX :size="19"/></button></div><ConnectionSetup @connected="setup_open && close_setup()"/><PackagePicker/><AppearanceSettings/><template v-if="setup_was_opened"><GestureSettings @opened="setup_open=false"/><FavoriteSettings @opened="setup_open=false"/></template><DiagnosticsView/></aside>
   <ControlsCard v-if="!embed"/>
  </div>
  <InterfaceGraph v-if="shell.application && !embed"/>
  <MachinePreview v-if="shell.application && !embed"/>
  <HostPreview v-if="shell.application && !embed"/>
  <ConnectionRecovery v-if="shell.application"/>
  <ScreenAiEditor v-if="ai_session" :session="ai_session" @closed="ai_session=undefined"/>
  <footer v-if="shell.application && !embed" class="workspace-footer"><span><IconPlugConnected :size="14"/>{{ shell.snapshot?.phase==='importing' ? 'Loading panel…' : shell.snapshot?.selected_interface_id ? 'Panel loaded' : 'Ready to load a panel' }}</span><span>Adaptive content runtime</span></footer>
 </main>
</template>
<script setup lang="ts">
import { nextTick, ref, shallowRef, computed, watch, onMounted, onBeforeUnmount } from 'vue';
import { make_application, read_theme } from './application';
import { embed_config, start_embed } from './embed';
import { IconSettings, IconMaximize, IconFocus2, IconCircle, IconSquare, IconPlayerPlay, IconPlugConnected, IconX, IconLayersIntersect, IconChevronLeft, IconChevronRight, IconSquaresDiagonal } from '@tabler/icons-vue';
import { DISPLAY_PRESETS, DEFAULT_DISPLAY } from './display_presets';
import { THEMES } from './desktop/themes';
import { ROUND_LAYOUTS, DEFAULT_ROUND_LAYOUT } from './round_layouts';
import { printer_demo_source } from './demo_package';
import type { BrowserSettings } from '@smoothie-control/browser-platform';
import { use_shell } from './stores/shell';
import PackagePicker from './components/PackagePicker.vue';
import ConnectionSetup from './components/ConnectionSetup.vue';
import ConnectionRecovery from './components/ConnectionRecovery.vue';
import AppearanceSettings from './components/AppearanceSettings.vue';
import GestureSettings from './components/GestureSettings.vue';
import FavoriteSettings from './components/FavoriteSettings.vue';
import DiagnosticsView from './components/DiagnosticsView.vue';
import DisplayStage from './components/DisplayStage.vue';
import ControlsCard from './components/ControlsCard.vue';
import InterfacePicker from './components/InterfacePicker.vue';
import InterfaceGraph from './components/InterfaceGraph.vue';
import MachinePreview from './components/MachinePreview.vue';
import HostPreview from './components/HostPreview.vue';
import ScreenAiEditor from './components/ScreenAiEditor.vue';
import { web_screen_ai_editor, type WebScreenAiSession } from './screen_ai_editor';
const ai_session=shallowRef<WebScreenAiSession>();
const embed=embed_config();let stop_embed:(()=>void)|undefined;
const initial_display=new URL(window.location.href).searchParams.get('display');
const initial_round=new URL(window.location.href).searchParams.get('round');
const round_id=ref(ROUND_LAYOUTS.some(option=>option.id===initial_round)?initial_round!:DEFAULT_ROUND_LAYOUT.id);const round_option=computed(()=>ROUND_LAYOUTS.find(option=>option.id===round_id.value)??DEFAULT_ROUND_LAYOUT);const show_floats=ref(new URL(window.location.href).searchParams.get('floats')==='1');
function step_round(delta:number):void{const index=ROUND_LAYOUTS.findIndex(option=>option.id===round_id.value);round_id.value=ROUND_LAYOUTS[(index+delta+ROUND_LAYOUTS.length)%ROUND_LAYOUTS.length]!.id;}
const display_id=ref(DISPLAY_PRESETS.some(preset=>preset.id===initial_display)?initial_display!:DEFAULT_DISPLAY.id);const base_display=computed(()=>DISPLAY_PRESETS.find(preset=>preset.id===display_id.value)??DEFAULT_DISPLAY);const display=computed(()=>base_display.value.shape==='round'?{...base_display.value,round_layout:round_option.value.layout}:base_display.value);const fit=ref(new URL(window.location.href).searchParams.get('zoom')!=='actual');const setup_open=ref(false);
/** Reveal the scaled panel even when the configuration controls extend above the fold. */
async function fit_panel():Promise<void>{
 fit.value=true;
 await nextTick();
 document.querySelector('#workspace > .display-stage')?.scrollIntoView({block:'nearest'});
}
const themes=THEMES;
const customizing=ref(false);
const groups=[...new Set(DISPLAY_PRESETS.map(preset=>preset.group))];
watch([display_id,fit,round_id,show_floats],()=>{const url=new URL(window.location.href);url.searchParams.set('display',display_id.value);if(base_display.value.shape==='round')url.searchParams.set('round',round_id.value);else url.searchParams.delete('round');if(show_floats.value)url.searchParams.set('floats','1');else url.searchParams.delete('floats');if(fit.value)url.searchParams.delete('zoom');else url.searchParams.set('zoom','actual');window.history.replaceState(null,'',url);});
async function load_demo():Promise<void>{if(!shell.application)return;const source=printer_demo_source();if(!source.ok){shell.error=source.error.message;return;}await shell.perform(()=>shell.application!.select_package({kind:'source',source:source.value}),'Printer demo ready');}
async function set_theme(id:BrowserSettings['theme']):Promise<void>{const current=shell.snapshot?.settings;if(!current||!shell.application)return;const theme=read_theme(id);if(!theme.ok){shell.error=theme.error.message;return;}await shell.perform(()=>shell.application!.update_settings({...current,theme:id},theme.value));}
const shell=use_shell();
const reduced_motion=computed(()=>{
 const display_settings=shell.snapshot?.host_preview?.settings.display;
 return !!display_settings&&typeof display_settings==='object'&&!Array.isArray(display_settings)&&'reduced_motion' in display_settings&&display_settings.reduced_motion===true;
});
const setup_panel=ref<HTMLElement>();
/** Return to the visible toolbar when closing the inspector, including on phones. */
async function close_setup():Promise<void> {
 setup_open.value=false;
 await nextTick();
 if(!setup_open.value)document.querySelector<HTMLButtonElement>('.setup-toggle')?.focus();
}
/** Reveal the actual form even when the inspector stacks below the preview. */
function reveal_setup():void {
 const panel=setup_panel.value;
 if(!panel)return;
 panel.scrollTop=0;
 panel.focus({preventScroll:true});
 panel.scrollIntoView({block:'start'});
}
const connection_label=computed(()=>{
 const state=shell.snapshot?.machine?.connection_state;
 if(!state || state==='disconnected')return 'Connect · Disconnected';
 if(state==='error')return 'Connection failed · Setup';
 if(state==='connecting')return 'Connecting…';
 if(state==='closing')return 'Disconnecting…';
 return 'Connected · Setup';
});
/** The connection shortcut always targets the first section of setup. */
function open_connection():void {
 if(setup_open.value)reveal_setup();
 else setup_open.value=true;
}
/** These settings read every screen of the interface, so they wait until setup is first opened. */
const setup_was_opened=ref(setup_open.value);watch(setup_open,open=>{if(open)setup_was_opened.value=true;},{flush:'sync'});
watch(setup_open,async open=>{
 if(!open)return;
 await nextTick();
 if(setup_open.value)reveal_setup();
});
/** Remove only this notification. Machine state and the diagnostic log are unaffected. */
function dismiss_error():void {
 shell.ignored_error=shell.snapshot?.error;
 shell.error=undefined;
}
watch(()=>shell.snapshot,(snapshot,previous)=>{
 if(previous && snapshot?.phase==='ready' && snapshot.runtime.screen_instance_id!==previous.runtime.screen_instance_id
    && snapshot.error===previous.error)shell.ignored_error=previous.error;
});
const construction_error=ref<string>();
/** Start a fresh browser session after application construction fails. */
function reload_page():void{window.location.reload();}
watch(()=>shell.snapshot?.settings.theme,theme=>{if(theme)document.documentElement.dataset.theme=theme;});
let feedback_timer:ReturnType<typeof setTimeout>|undefined;
watch(()=>shell.message,message=>{if(feedback_timer)clearTimeout(feedback_timer);if(message)feedback_timer=setTimeout(()=>{if(shell.message===message)shell.message=undefined;},5000);});
onMounted(()=>{window.addEventListener('smoothie-storage-blocked',shell.mark_storage_blocked);const created=make_application(web_screen_ai_editor(session=>{ai_session.value=session;}));if(!created.ok){construction_error.value=created.error.message;return;}shell.attach(created.value);const started=embed?shell.recover_storage({restore_selection:false}).then(()=>start_embed(created.value,embed,()=>shell.snapshot?.machine?.connection_state)).then(stop=>{stop_embed=stop;}):shell.recover_storage({restore_selection:false});void started;});
onBeforeUnmount(()=>{stop_embed?.();if(feedback_timer)clearTimeout(feedback_timer);window.removeEventListener('smoothie-storage-blocked',shell.mark_storage_blocked);const application=shell.application;void shell.flush_preferences().finally(()=>{shell.detach();return application?.dispose();}).catch(()=>undefined);});
</script>
<style scoped>
.startup-reload {
 margin-top: 8px;
 min-height: 44px;
}
</style>
