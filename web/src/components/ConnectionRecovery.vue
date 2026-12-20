<template>
 <dialog ref="dialog" class="controller-recovery" aria-labelledby="controller-recovery-title" @cancel.prevent>
  <h1 id="controller-recovery-title">Connect to the controller</h1>
  <p role="status">{{ message }}</p>
  <p v-if="!connecting && (shell.error || shell.snapshot?.error)" role="alert">{{ shell.error ?? shell.snapshot?.error?.message }}</p>
  <ConnectionSetup v-if="setup_opened" recovery/>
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
const connecting = computed(() => ['connecting','closing'].includes(shell.snapshot?.machine?.connection_state ?? ''));
const message = computed(() => {
    const kind = shell.snapshot?.connection_transport;
    const transport = kind ? {serial:'Web Serial',http:'HTTP',websocket:'WebSocket'}[kind] : '';
    const link = transport ? ' via '+transport : '';
    switch (shell.snapshot?.machine?.connection_state) {
        case 'connecting': return 'Connecting to the controller'+link+'…';
        case 'closing': return 'Closing the previous connection…';
        case 'error': return 'Connection'+link+' failed.';
        default: return transport ? 'Disconnected · last used '+transport : 'No controller connected yet';
    }
});

watchEffect(() => {
    const surface = dialog.value;
    if (!surface) return;
    if (visible.value && !shell.snapshot?.alarm_active) {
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
.controller-recovery :deep(.tool-panel) { padding: .75rem 0 0; border-bottom: 0; }
/* The connect action stays in view on short windows while the fields scroll under it. */
.controller-recovery :deep(.connection-actions) {
    position: sticky;
    bottom: -1rem;
    padding: .5rem 0 1rem;
    background: var(--surface, #18212a);
}
</style>
