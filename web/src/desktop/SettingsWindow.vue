<template>
 <div class="sw" :data-theme="theme">
  <nav class="sw-nav" aria-label="Settings sections">
   <div class="sw-brand"><span class="sw-mark">S</span><span>Smoothie<span class="dim">Control</span></span></div>
   <button v-for="item in SECTIONS" :key="item.id" class="sw-link" :class="{'is-active':item.id===desktop.section}" :aria-current="item.id===desktop.section?'page':undefined" @click="desktop.go(item.id)"><component :is="item.icon" :size="19" aria-hidden="true"/>{{ item.label }}</button>
   <div class="sw-nav-foot"><span class="sw-dot" :data-state="connection"/>{{ connection }}</div>
  </nav>
  <main class="sw-main">
   <header class="sw-head"><div><h1>{{ active.label }}</h1><p>{{ active.blurb }}</p></div><button class="sw-close" @click="desktop.popups.settings=false">Done</button></header>
   <p v-if="shell.error || shell.snapshot?.error" role="alert" class="notice error">{{ shell.error ?? shell.snapshot?.error?.message }}<button class="notice-x" aria-label="Dismiss" @click="shell.error=undefined"><IconX :size="14"/></button></p>
   <p v-if="shell.message" role="status" class="notice ok">{{ shell.message }}</p>
   <div class="sw-body">
    <template v-if="desktop.section==='interface'">
     <section class="sw-card"><h2><IconLayoutDashboard :size="20" aria-hidden="true"/>Choose an interface</h2><p>Each interface is a set of YAML screens. Picking one reloads the panel from those files.</p><InterfaceGallery/></section>
     <section class="sw-card flush"><h2><IconDeviceSdCard :size="20" aria-hidden="true"/>SD card and machine detection</h2><InterfacePicker/></section>
     <PackagePicker/>
     <section class="sw-card"><h2><IconSitemap :size="20" aria-hidden="true"/>Screens</h2><p>Inspect how the selected interface's screens link together.</p><InterfaceGraph/></section>
    </template>
    <DisplaySettings v-else-if="desktop.section==='display'"/>
    <template v-else-if="desktop.section==='connection'"><ConnectionSetup/></template>
    <AppearanceSection v-else-if="desktop.section==='appearance'"/>
    <template v-else-if="desktop.section==='input'">
     <section class="sw-card"><h2><IconDeviceGamepad2 :size="20" aria-hidden="true"/>Simulated controls</h2><p>The on-screen encoder, cross and two-button pads, with keyboard shortcuts.</p><div class="actions"><button @click="desktop.open_window('controls')">Open controls window</button></div></section>
     <GestureSettings/><FavoriteSettings/>
    </template>
    <template v-else-if="desktop.section==='simulation'"><MachinePreview/><HostPreview/></template>
    <WindowSettings v-else-if="desktop.section==='window'"/>
    <template v-else><AboutPanel/><DiagnosticsView/></template>
   </div>
  </main>
 </div>
</template>
<script setup lang="ts">
import { computed, type Component } from 'vue';
import { IconLayoutDashboard, IconDeviceDesktop, IconPlugConnected, IconPalette, IconKeyboard, IconTestPipe, IconAppWindow, IconInfoCircle, IconDeviceSdCard, IconSitemap, IconDeviceGamepad2, IconX } from '@tabler/icons-vue';
import { use_desktop, type SectionId } from './store';
import { use_shell } from '../stores/shell';
import InterfaceGallery from './InterfaceGallery.vue';
import DisplaySettings from './DisplaySettings.vue';
import WindowSettings from './WindowSettings.vue';
import AppearanceSection from './AppearanceSection.vue';
import AboutPanel from './AboutPanel.vue';
import InterfacePicker from '../components/InterfacePicker.vue';
import PackagePicker from '../components/PackagePicker.vue';
import InterfaceGraph from '../components/InterfaceGraph.vue';
import ConnectionSetup from '../components/ConnectionSetup.vue';
import GestureSettings from '../components/GestureSettings.vue';
import FavoriteSettings from '../components/FavoriteSettings.vue';
import MachinePreview from '../components/MachinePreview.vue';
import HostPreview from '../components/HostPreview.vue';
import DiagnosticsView from '../components/DiagnosticsView.vue';

interface Section { id: SectionId; label: string; blurb: string; icon: Component }
const SECTIONS: readonly Section[] = [
 { id: 'interface', label: 'Interface', blurb: 'Which set of YAML screens the panel shows.', icon: IconLayoutDashboard },
 { id: 'display', label: 'Display', blurb: 'Panel shape, resolution, layout and window scale.', icon: IconDeviceDesktop },
 { id: 'connection', label: 'Connection', blurb: 'Connect to a Smoothieboard over USB serial or the network.', icon: IconPlugConnected },
 { id: 'appearance', label: 'Appearance', blurb: 'Theme, density and sound.', icon: IconPalette },
 { id: 'input', label: 'Input', blurb: 'Controls, special presses and favorites.', icon: IconKeyboard },
 { id: 'simulation', label: 'Simulation', blurb: 'Preview machine types and live data without hardware.', icon: IconTestPipe },
 { id: 'window', label: 'Window', blurb: 'Title bar, position, shortcuts and serial devices.', icon: IconAppWindow },
 { id: 'about', label: 'About', blurb: 'Versions, diagnostics and developer tools.', icon: IconInfoCircle },
];
const desktop = use_desktop();
const shell = use_shell();
const active = computed(() => SECTIONS.find(item => item.id === desktop.section) ?? SECTIONS[0]!);
const theme = computed(() => shell.snapshot?.settings.theme ?? 'material-dark');
const connection = computed(() => shell.snapshot?.machine?.connection_state ?? 'disconnected');
</script>
