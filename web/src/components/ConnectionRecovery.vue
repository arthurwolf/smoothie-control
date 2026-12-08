<template>
 <dialog ref="dialog" class="controller-recovery" aria-labelledby="controller-recovery-title" @cancel.prevent>
  <h1 id="controller-recovery-title">Restore the controller connection</h1>
  <p role="status">{{ message }}</p>
  <p v-if="shell.error || shell.snapshot?.error" role="alert">{{ shell.error ?? shell.snapshot?.error?.message }}</p>
  <ConnectionSetup v-if="setup_opened"/>
 </dialog>
</template>

<script setup lang="ts">
import { computed, ref, watchEffect } from 'vue';
import { use_shell } from '../stores/shell';
import ConnectionSetup from './ConnectionSetup.vue';

const shell = use_shell();
const dialog = ref<HTMLDialogElement>();
const setup_opened = ref(false);
const visible = computed(() => shell.snapshot?.runtime.screen_id === 'system_connection_recovery');
const message = computed(() => {
    switch (shell.snapshot?.machine?.connection_state) {
        case 'connecting': return 'Connecting to the controller…';
        case 'closing': return 'Waiting for the previous connection to close…';
        case 'error': return 'The connection failed. Check the profile and try again.';
        default: return 'Choose a controller profile and connect to continue.';
    }
});

watchEffect(() => {
    const surface = dialog.value;
    if (!surface) return;
    if (visible.value) {
        setup_opened.value = true;
        if (!surface.open) surface.showModal();
    } else if (surface.open) {
        surface.close();
    }
});
</script>

<style scoped>
.controller-recovery {
    background: var(--surface, #18212a);
    color: var(--text, #eaf0f6);
    border: 1px solid var(--border, #485667);
    width: min(36rem, calc(100vw - 1.5rem));
    max-height: calc(100dvh - 1.5rem);
    padding: 1rem;
    border-radius: .6rem;
    overflow: auto;
}
.controller-recovery::backdrop { background: #070b11db; }
.controller-recovery h1 { margin: 0; font-size: 1.25rem; }
</style>
