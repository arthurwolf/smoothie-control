<template>
 <button type="button" class="control-key" :class="[`key-${button}`, {'is-lit':lit}]" tabindex="-1" :aria-label="`${label}${shortcut ? `, keyboard ${shortcut}` : ''}`"
  @pointerdown="emit('down', $event)" @pointerup="emit('up', $event)" @pointercancel="emit('up', $event)" @lostpointercapture="emit('up', $event)"
  @click="on_click" @contextmenu.prevent>
  <component :is="icon" :size="20" aria-hidden="true"/>
  <span class="key-label">{{ label }}</span>
  <kbd v-if="shortcut" class="key-shortcut">{{ shortcut }}</kbd>
 </button>
</template>
<script setup lang="ts">
import type { Component } from 'vue';
import type { ControlButton } from '@smoothie-control/browser-platform';

defineProps<{ button: ControlButton; label: string; shortcut?: string; icon: Component; lit: boolean }>();
const emit = defineEmits<{ (event: 'down', pointer: PointerEvent): void; (event: 'up', pointer: PointerEvent): void; (event: 'tap'): void }>();

/** Pointer presses are handled by pointerdown/up; a click without a pointer (detail 0) comes from assistive technology. */
function on_click(event: MouseEvent): void {
 if (event.detail === 0) emit('tap');
}
</script>
