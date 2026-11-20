import { defineStore } from 'pinia';
import { computed, reactive, ref } from 'vue';
import { DEFAULT_SETTINGS, type AppInfo, type DesktopBridge, type DesktopSettings, type WinState } from '../../../desktop/src/shared/ipc';
import { DISPLAY_PRESETS, DEFAULT_DISPLAY, type DisplayPreset } from '../display_presets';
import { ROUND_LAYOUTS, DEFAULT_ROUND_LAYOUT } from '../round_layouts';

export type SectionId = 'interface' | 'display' | 'connection' | 'appearance' | 'input' | 'simulation' | 'window' | 'about';

/** The Electron preload bridge, or undefined when the app runs in a plain browser. */
export function desktop_bridge(): DesktopBridge | undefined { return (window as Window & { smoothieDesktop?: DesktopBridge }).smoothieDesktop; }

/** Desktop shell state: persisted window/display preferences (owned by the main process) and which pop-up windows are open. */
export const use_desktop = defineStore('desktop', () => {
 const bridge = desktop_bridge()!;
 const settings = ref<DesktopSettings>({ ...DEFAULT_SETTINGS });
 const ready = ref(false);
 const win = ref<WinState>({ fullscreen: false, focused: true });
 const info = ref<AppInfo>();
 const popups = reactive({ settings: false, controls: false });
 const section = ref<SectionId>('interface');

 async function init(): Promise<void> {
  settings.value = await bridge.settings.get();
  section.value = (settings.value.settings_section as SectionId) || 'interface';
  bridge.settings.onChange(next => { settings.value = next; });
  bridge.onWindowState(next => { win.value = next; });
  info.value = await bridge.info();
  ready.value = true;
 }
 /** Optimistic local update; the main process validates, persists and broadcasts the final value. */
 function set(patch: Partial<DesktopSettings>): void { settings.value = { ...settings.value, ...patch }; void bridge.settings.set(patch); }
 function open_window(kind: 'settings' | 'controls', target?: string): void {
  if (kind === 'settings' && target) go(target as SectionId);
  if (popups[kind]) bridge.window.focus(kind); else popups[kind] = true;
 }
 function go(next: SectionId): void { section.value = next; set({ settings_section: next }); }
 const round_option = computed(() => ROUND_LAYOUTS.find(option => option.id === settings.value.round_id) ?? DEFAULT_ROUND_LAYOUT);
 const base_display = computed<DisplayPreset>(() => DISPLAY_PRESETS.find(preset => preset.id === settings.value.display_id) ?? DEFAULT_DISPLAY);
 const display = computed<DisplayPreset>(() => base_display.value.shape === 'round' ? { ...base_display.value, round_layout: round_option.value.layout } : base_display.value);
 return { bridge, settings, ready, win, info, popups, section, init, set, open_window, go, round_option, base_display, display };
});
