<template>
 <div class="sw-stack">
  <section class="sw-card"><h2><IconAppWindow :size="20" aria-hidden="true"/>Display window</h2>
   <label class="switch"><input type="checkbox" :checked="s.titlebar" @change="flag('titlebar',$event)"><span><strong>Title bar</strong><small>A slim bar with move, controls, settings, minimize and close. Off gives the bare panel; Alt + drag still moves it.</small></span></label>
   <label class="switch"><input type="checkbox" :checked="s.shadow" @change="flag('shadow',$event)"><span><strong>Drop shadow</strong><small>Soft shadow around the panel.</small></span></label>
   <label class="switch"><input type="checkbox" :checked="s.always_on_top" @change="flag('always_on_top',$event)"><span><strong>Keep above other windows</strong><small>Useful next to a CAM program or camera view.</small></span></label>
   <label class="switch"><input type="checkbox" :checked="s.remember_position" @change="flag('remember_position',$event)"><span><strong>Remember window position</strong><small>Restores the place and screen at the next start.</small></span></label>
   <label class="field" for="desktop-opacity">Opacity <output for="desktop-opacity">{{ Math.round(s.opacity*100) }}%</output><input id="desktop-opacity" type="range" min="0.3" max="1" step="0.05" :value="s.opacity" @input="desktop.set({opacity:Number(($event.target as HTMLInputElement).value)})"></label>
   <div class="actions"><button @click="desktop.bridge.window.center()">Center on screen</button><button @click="desktop.bridge.window.toggleFullscreen()">Full screen (F11)</button></div>
  </section>
  <section class="sw-card"><h2><IconDeviceGamepad2 :size="20" aria-hidden="true"/>Controls window</h2>
   <label class="switch"><input type="checkbox" :checked="s.controls_on_top" @change="flag('controls_on_top',$event)"><span><strong>Keep above other windows</strong><small>Keeps the simulated buttons reachable while the panel has focus.</small></span></label>
   <div class="actions"><button @click="desktop.open_window('controls')">Open controls</button></div>
  </section>
  <section class="sw-card"><h2><IconUsb :size="20" aria-hidden="true"/>Serial devices</h2>
   <label class="switch"><input type="checkbox" :checked="s.auto_select_serial" @change="flag('auto_select_serial',$event)"><span><strong>Reuse the approved device</strong><small>When exactly one previously approved board is plugged in, Connect uses it without asking.</small></span></label>
   <p>{{ s.serial_known.length }} approved device{{ s.serial_known.length===1?'':'s' }}.</p>
   <div class="actions"><button :disabled="!s.serial_known.length" @click="desktop.set({serial_known:[]})">Forget approved devices</button></div>
  </section>
  <section class="sw-card"><h2><IconKeyboard :size="20" aria-hidden="true"/>Shortcuts</h2>
   <dl class="shortcuts"><template v-for="[keys,what] in shortcuts" :key="keys"><dt><kbd>{{ keys }}</kbd></dt><dd>{{ what }}</dd></template></dl>
  </section>
  <section class="sw-card"><h2><IconRestore :size="20" aria-hidden="true"/>Reset</h2>
   <p>Restores window, display and interface choices. Approved serial devices and the machine profiles saved in the app are kept.</p>
   <div class="actions"><button @click="reset">Reset desktop settings</button><button @click="desktop.bridge.app.openUserData()">Open settings folder</button></div>
  </section>
 </div>
</template>
<script setup lang="ts">
import { computed } from 'vue';
import { IconAppWindow, IconDeviceGamepad2, IconUsb, IconKeyboard, IconRestore } from '@tabler/icons-vue';
import type { DesktopSettings } from '../../../desktop/src/shared/ipc';
import { use_desktop } from './store';
const desktop = use_desktop();
const s = computed(() => desktop.settings);
const shortcuts: readonly (readonly [string, string])[] = [['Right click', 'Menu for the display window'], ['Ctrl + ,', 'Settings'], ['Ctrl + K', 'Controls'], ['Alt + drag', 'Move the window'], ['Ctrl + scroll', 'Resize the panel'], ['Ctrl + / −  / 0', 'Larger / smaller / 100%'], ['F11', 'Full screen'], ['F12', 'Developer tools'], ['Ctrl + Q', 'Quit']];
function flag(key: 'titlebar' | 'shadow' | 'always_on_top' | 'remember_position' | 'controls_on_top' | 'auto_select_serial', event: Event): void { desktop.set({ [key]: (event.target as HTMLInputElement).checked } as Partial<DesktopSettings>); }
async function reset(): Promise<void> { desktop.settings = await desktop.bridge.settings.reset(); }
</script>
