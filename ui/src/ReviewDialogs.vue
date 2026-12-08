<template>
    <dialog v-if="shortcuts" open class="review-dialog shortcuts-dialog" aria-labelledby="shortcuts-title">
        <h2 id="shortcuts-title">Ctrl shortcuts</h2>
        <dl>
            <div><dt><kbd>Space</kbd></dt><dd>Start or stop dictation</dd></div>
            <div><dt><kbd>Enter</kbd></dt><dd>Add a line in the note</dd></div>
        </dl>
        <button type="button" class="action" @click="emit('close-shortcuts')">Close <kbd>Esc</kbd></button>
    </dialog>
    <dialog v-if="dictation" open class="review-dialog" aria-labelledby="dictation-title">
        <h2 id="dictation-title">Dictation</h2>
        <p class="dictation-text" aria-label="Live transcript" aria-live="polite">{{ transcript || 'Your transcript will appear here.' }}</p>
        <p class="quiet" role="status">{{ status }}</p>
        <button type="button" class="action" :disabled="!canStop && !finished" @click="emit('dictation-action')">
            {{ finished ? 'Close' : 'Stop dictation' }} <kbd v-if="canStop">Ctrl+Space</kbd>
        </button>
    </dialog>
</template>

<script setup lang="ts">
defineProps<{ shortcuts: boolean; dictation: boolean; transcript: string; status: string; canStop: boolean; finished: boolean }>();
const emit = defineEmits<{ 'close-shortcuts': []; 'dictation-action': [] }>();
</script>
