<template><div ref="surface" class="runtime-surface" aria-label="Content display"/></template>
<script setup lang="ts">
import { ref, onMounted, onBeforeUnmount } from 'vue';
import { use_shell } from '../stores/shell';
const shell=use_shell();const surface=ref<HTMLElement>();let release:(()=>void)|undefined;
onMounted(()=>{if(!surface.value||!shell.application)return;const mounted=shell.application.mount(surface.value);if(mounted.ok)release=mounted.value;else shell.error=mounted.error.message;});
onBeforeUnmount(()=>release?.());
</script>
