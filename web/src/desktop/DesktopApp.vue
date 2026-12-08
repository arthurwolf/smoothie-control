<template>
 <div class="desk" :class="{'is-fullscreen':desktop.win.fullscreen,'has-shadow':desktop.settings.shadow,'is-blurred':!desktop.win.focused}" :style="{opacity: linux_panel_opacity}" :data-theme="theme" @pointerdown.capture="on_pointerdown" @wheel.capture="on_wheel">
  <header v-if="show_titlebar" class="desk-titlebar" :style="{width:`${panel_width}px`}">
   <span class="desk-mark" aria-hidden="true">S</span>
   <span class="desk-title">{{ title }}</span>
   <span class="desk-status" :data-state="connection" :title="`Machine: ${connection}`"><span class="sw-dot" :data-state="connection"/><span class="desk-status-text">{{ connection }}</span></span>
   <button class="desk-btn" title="Controls (Ctrl+K)" aria-label="Controls" @click="desktop.open_window('controls')"><IconDeviceGamepad2 :size="16"/></button>
   <button class="desk-btn" title="Settings (Ctrl+,)" aria-label="Settings" @click="desktop.open_window('settings')"><IconSettings :size="16"/></button>
   <button class="desk-btn" :class="{'is-on':desktop.settings.always_on_top}" :title="desktop.settings.always_on_top?'Stop keeping on top':'Keep on top'" aria-label="Keep on top" @click="desktop.set({always_on_top:!desktop.settings.always_on_top})"><IconPinFilled v-if="desktop.settings.always_on_top" :size="15"/><IconPin v-else :size="15"/></button>
   <button class="desk-btn" title="Minimize" aria-label="Minimize" @click="desktop.bridge.window.minimize()"><IconMinus :size="16"/></button>
   <button class="desk-btn desk-close" title="Close" aria-label="Close" @click="desktop.bridge.window.close()"><IconX :size="16"/></button>
  </header>
  <div ref="stage" class="desk-stage">
   <div class="desk-placement" :style="{width:`${display.width*scale}px`,height:`${display.height*scale}px`}">
    <div class="device-frame desk-frame" :class="{'is-round':display.shape==='round'}" :style="{width:`${display.width}px`,height:`${display.height}px`,transform:`scale(${scale})`}">
     <RuntimeSurface v-if="shell.application" :display="display"/>
     <div v-if="!shell.snapshot?.selected_interface_id" class="device-empty" :class="{'is-short':display.height<=200}"><span class="empty-mark">S</span><h2>{{ construction_error ? 'Could not start' : 'Loading interface…' }}</h2><p :tabindex="construction_error ? 0 : undefined" data-panel-keyboard="local">{{ construction_error ?? 'Choose an interface in Settings if this takes long.' }}</p><button v-if="construction_error" data-panel-keyboard="local" @click="reload_page">Reload panel</button><button v-else @click="desktop.open_window('settings','interface')">Open settings</button></div>
    </div>
    <svg v-if="desktop.settings.show_floats && geometry && display.shape==='round'" class="float-overlay" :style="{width:`${display.width*scale}px`,height:`${display.height*scale}px`}" :viewBox="`0 0 ${display.width} ${display.height}`" aria-hidden="true"><circle :cx="geometry.cx" :cy="geometry.cy" :r="geometry.radius"/><rect v-for="(f,index) in geometry.floats" :key="index" :x="f.x" :y="f.y" :width="f.width" :height="f.height"/></svg>
   </div>
  </div>
  <div class="desk-toasts" aria-live="polite">
   <p v-if="shell.error || shell.snapshot?.error" role="alert" class="toast error">{{ shell.error ?? shell.snapshot?.error?.message }}<button class="toast-x" aria-label="Dismiss" @click="shell.error=undefined"><IconX :size="13"/></button></p>
   <p v-if="shell.snapshot?.prior_outcome_unknown" role="alert" class="toast warn">The previous session may have ended with a command in flight. Reconcile the machine state before continuing.</p>
   <p v-if="shell.storage_blocked" role="alert" class="toast warn">Storage is waiting for another Smoothie Control window. Close it, then restart.</p>
   <p v-if="shell.message" role="status" class="toast">{{ shell.message }}</p>
  </div>
  <button v-if="!desktop.win.fullscreen" class="desk-grip" aria-label="Resize panel" title="Drag to resize" @pointerdown.stop.prevent="grip_down"><svg viewBox="0 0 16 16" width="14" height="14" aria-hidden="true"><path d="M14 4 4 14M14 9l-5 5M14 14l0 0" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" fill="none"/></svg></button>
  <ConnectionRecovery v-if="shell.application"/>
  <PopupWindow name="smoothie-settings" title="Smoothie Control Settings" :open="desktop.popups.settings" @closed="desktop.popups.settings=false"><SettingsWindow/></PopupWindow>
  <PopupWindow name="smoothie-controls" title="Smoothie Control Controls" :open="desktop.popups.controls" keep forward-keys @closed="desktop.popups.controls=false"><ControlsCard windowed/></PopupWindow>
 </div>
</template>
<script setup lang="ts">
import { computed, onBeforeUnmount, onMounted, ref, watch } from 'vue';
import { IconDeviceGamepad2, IconSettings, IconPin, IconPinFilled, IconMinus, IconX } from '@tabler/icons-vue';
import { round_geometry } from '@smoothie-control/core';
import type { BrowserSettings } from '@smoothie-control/browser-platform';
import { MARGIN, type DesktopCommand } from '../../../desktop/src/shared/ipc';
import { make_application, read_theme } from '../application';
import { printer_demo_source } from '../demo_package';
import { DISPLAY_PRESETS } from '../display_presets';
import { INTERFACE_SETS, interface_set_source } from '../interface_sets';
import { use_shell } from '../stores/shell';
import { use_desktop } from './store';
import { THEMES } from './themes';
import RuntimeSurface from '../components/RuntimeSurface.vue';
import ConnectionRecovery from '../components/ConnectionRecovery.vue';
import ControlsCard from '../components/ControlsCard.vue';
import PopupWindow from './PopupWindow.vue';
import SettingsWindow from './SettingsWindow.vue';

const shell = use_shell();
const desktop = use_desktop();
const display = computed(() => desktop.display);
const construction_error = ref<string>();
function reload_page(): void { window.location.reload(); }
const stage = ref<HTMLElement>();
const stage_size = ref({ width: 360, height: 360 });
const theme = computed(() => shell.snapshot?.settings.theme ?? 'material-dark');
// Electron's native window opacity is unavailable on Linux.
const linux_panel_opacity = computed(() => desktop.info?.platform === 'linux' ? desktop.settings.opacity : undefined);
const connection = computed(() => shell.snapshot?.machine?.connection_state ?? 'disconnected');
const show_titlebar = computed(() => desktop.settings.titlebar && !desktop.win.fullscreen);
const geometry = computed(() => display.value.shape === 'round' && display.value.round_layout && display.value.round_layout.kind !== 'safe_square' ? round_geometry({ width: display.value.width, height: display.value.height, safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } }, display.value.round_layout) : undefined);
/** The panel always fills the window: the window is sized from the scale setting, and fullscreen or a resize just refits. */
const scale = computed(() => Math.max(0.05, Math.min(stage_size.value.width / display.value.width, stage_size.value.height / display.value.height, 8)));
const panel_width = computed(() => Math.round(display.value.width * scale.value));

/** Interface family the loaded package belongs to: a built-in id, `demo`, or `custom` for imported folders. */
const current_interface = computed(() => {
 const id = shell.snapshot?.selected_package_id;
 if (!id) return undefined;
 if (id === 'smoothie-control.demo.fdm') return 'demo';
 return INTERFACE_SETS.find(family => id === `smoothie-control.interface.${family.id}`)?.id ?? 'custom';
});
const CATALOGUE = [{ id: 'demo', label: 'Printer demo' }, ...INTERFACE_SETS.map(family => ({ id: family.id, label: family.label }))];
const label_of = (id: string | undefined): string => id === 'custom' ? 'Imported package' : CATALOGUE.find(item => item.id === id)?.label ?? '';
const title = computed(() => label_of(current_interface.value) || 'Smoothie Control');

let applying = false;
async function apply_interface(id: string, mode: 'explicit' | 'startup-fallback' = 'explicit'): Promise<void> {
 const application = shell.application;
 if (!application || applying || id === 'custom') return;
 applying = true;
 try {
  const source = id === 'demo' ? printer_demo_source() : await interface_set_source(id);
  // An import can start or finish while the built-in files are being fetched.
  if (mode === 'startup-fallback' && (shell.snapshot?.selected_interface_id || shell.snapshot?.phase === 'importing')) {
   if (source.ok) source.value.dispose();
   const active = current_interface.value;
   if (active && active !== desktop.settings.interface_id) desktop.set({ interface_id: active });
   return;
  }
  if (!source.ok) { shell.error = source.error.message; return; }
  const result = await shell.perform(() => application.select_package({ kind: 'source', source: source.value }), `${label_of(id)} interface loaded.`);
  if (!result?.ok && current_interface.value) desktop.set({ interface_id: current_interface.value });
 } finally { applying = false; }
}
watch(() => desktop.settings.interface_id, id => { if (desktop.ready && shell.application && id !== current_interface.value) void apply_interface(id); });
watch(current_interface, id => { if (id && !applying && id !== desktop.settings.interface_id) desktop.set({ interface_id: id }); });

/** Reload the active package through the same admission path as package selection. */
async function reload_interface(): Promise<void> {
 const application = shell.application;
 if (!application || applying) return;
 const id = current_interface.value ?? desktop.settings.interface_id;
 if (id !== 'custom') {
  await apply_interface(id);
  return;
 }
 const interface_id = shell.snapshot?.selected_interface_id;
 if (!interface_id) {
  shell.error = 'Select an interface before reloading.';
  return;
 }
 applying = true;
 try {
  await shell.perform(() => application.select_package({ kind: 'stored', interface_id }), 'Imported package reloaded.');
 } finally { applying = false; }
}

function report(): void {
 const d = display.value;
 desktop.bridge.report({
  display: { width: d.width, height: d.height, round: d.shape === 'round', label: d.label },
  theme: theme.value, interface_id: current_interface.value ?? desktop.settings.interface_id, interface_label: label_of(current_interface.value), connection: connection.value,
  catalogue: CATALOGUE, displays: DISPLAY_PRESETS.map(preset => ({ id: preset.id, label: `${preset.label} · ${preset.width} × ${preset.height}`, group: preset.group })), themes: THEMES.map(item => ({ id: item.id, label: item.label })),
 });
}
watch([display, theme, current_interface, connection], report, { flush: 'post' });

async function set_theme(id: string): Promise<void> {
 const current = shell.snapshot?.settings; if (!current || !shell.application) return;
 const decoded = read_theme(id as BrowserSettings['theme']); if (!decoded.ok) { shell.error = decoded.error.message; return; }
 await shell.perform(() => shell.application!.update_settings({ ...current, theme: id as BrowserSettings['theme'] }, decoded.value));
}
function on_command(command: DesktopCommand): void {
 if (command.type === 'open') desktop.open_window(command.window, command.section);
 else if (command.type === 'set-theme') void set_theme(command.id);
 else if (command.type === 'reload-interface') void reload_interface();
 else shell.message = command.text;
}

// Alt + drag moves the window; Ctrl + wheel and the corner grip resize it.
let moving: { x: number; y: number } | undefined;
function on_pointerdown(event: PointerEvent): void {
 if (!event.altKey || event.button !== 0) return;
 event.preventDefault(); event.stopPropagation();
 moving = { x: event.screenX, y: event.screenY };
 desktop.bridge.window.moveStart();
 window.addEventListener('pointermove', move_pointer); window.addEventListener('pointerup', end_move, { once: true });
}
function move_pointer(event: PointerEvent): void { if (moving) desktop.bridge.window.moveTo(event.screenX - moving.x, event.screenY - moving.y); }
function end_move(): void { moving = undefined; window.removeEventListener('pointermove', move_pointer); }
function on_wheel(event: WheelEvent): void { if (!event.ctrlKey) return; event.preventDefault(); desktop.bridge.window.scaleBy(event.deltaY < 0 ? 1.08 : 1 / 1.08); }
let grip: { x: number; width: number; scale: number } | undefined;
function grip_down(event: PointerEvent): void {
 grip = { x: event.screenX, width: panel_width.value + 2 * MARGIN, scale: desktop.settings.scale };
 window.addEventListener('pointermove', grip_move); window.addEventListener('pointerup', grip_up, { once: true });
}
let grip_frame = 0;
function grip_move(event: PointerEvent): void {
 if (!grip) return; const start = grip; const x = event.screenX;
 cancelAnimationFrame(grip_frame);
 grip_frame = requestAnimationFrame(() => desktop.bridge.window.setScale(start.scale * Math.max(0.2, (start.width + (x - start.x)) / start.width)));
}
function grip_up(): void { grip = undefined; window.removeEventListener('pointermove', grip_move); }

let feedback_timer: ReturnType<typeof setTimeout> | undefined;
watch(() => shell.message, message => { if (feedback_timer) clearTimeout(feedback_timer); if (message) feedback_timer = setTimeout(() => { if (shell.message === message) shell.message = undefined; }, 4500); });
watch(theme, value => { document.documentElement.dataset.theme = value; }, { immediate: true });
let observer: ResizeObserver | undefined;
let release_command: (() => void) | undefined;

onMounted(async () => {
 document.body.classList.add('desk-main-body');
 window.addEventListener('smoothie-storage-blocked', shell.mark_storage_blocked);
 release_command = desktop.bridge.onCommand(on_command);
 if (stage.value) { observer = new ResizeObserver(entries => { const entry = entries[0]; if (entry) stage_size.value = { width: Math.max(1, entry.contentRect.width), height: Math.max(1, entry.contentRect.height) }; }); observer.observe(stage.value); }
 await desktop.init();
 report();
 const created = make_application();
 if (!created.ok) { construction_error.value = created.error.message; return; }
 shell.attach(created.value);
 await shell.recover_storage();
 report();
 if (!shell.snapshot?.selected_interface_id) await apply_interface(desktop.settings.interface_id === 'custom' ? 'universal' : desktop.settings.interface_id, 'startup-fallback');
 else if (current_interface.value) desktop.set({ interface_id: current_interface.value });
});
onBeforeUnmount(() => {
 if (feedback_timer) clearTimeout(feedback_timer);
 window.removeEventListener('smoothie-storage-blocked', shell.mark_storage_blocked);
 observer?.disconnect(); release_command?.();
 const application = shell.application;
 void shell.flush_preferences().finally(() => { shell.detach(); return application?.dispose(); }).catch(() => undefined);
});
</script>
