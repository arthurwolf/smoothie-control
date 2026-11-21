<!-- data-screen-instance/lifecycle/pending expose committed runtime state so browser checks can wait on transitions instead of timers. -->
<template><div ref="surface" class="runtime-surface" :data-screen-instance="shell.snapshot?.runtime.screen_instance_id" :data-lifecycle="shell.snapshot?.runtime.lifecycle" :data-pending="shell.snapshot?.runtime.pending_count" :style="{width:`${display.width}px`,height:`${display.height}px`}" aria-label="Content display"/></template>
<script setup lang="ts">
import { ref, onMounted, onBeforeUnmount, watch } from 'vue';
import type { DisplayPreset } from '../display_presets';
import { use_shell } from '../stores/shell';
const props=defineProps<{display:DisplayPreset}>();
const shell=use_shell();const surface=ref<HTMLElement>();let release:(()=>void)|undefined;
function mount():void{release?.();release=undefined;if(!surface.value||!shell.application)return;const mounted=shell.application.mount(surface.value,props.display);if(mounted.ok)release=mounted.value;else shell.error=mounted.error.message;}
onMounted(mount);watch(()=>props.display,mount,{flush:'post'});onBeforeUnmount(()=>release?.());
</script>
