<template>
 <div ref="dial" class="encoder-dial" role="img" aria-label="Rotary encoder dial: drag around the centre or scroll over it to rotate" :class="{'is-active':dragging}"
  @pointerdown="start_drag" @pointermove="drag" @pointerup="end_drag" @pointercancel="end_drag" @lostpointercapture="end_drag" @contextmenu.prevent>
  <div class="dial-knob" :style="{transform:`rotate(${angle}deg)`}"><span class="dial-mark"/></div>
 </div>
</template>
<script setup lang="ts">
import { ref, onMounted, onBeforeUnmount } from 'vue';

/** Degrees of dial travel per encoder detent (15 detents per turn). */
const DETENT_DEGREES = 24;
/** Wheel units per detent; line and page deltas are scaled to pixels first. */
const WHEEL_UNITS_PER_DETENT = 40;

defineProps<{ angle: number }>();
const emit = defineEmits<{ (event: 'detent', direction: 'cw' | 'ccw'): void }>();

const dial = ref<HTMLElement>();
const dragging = ref(false);
let last_angle = 0;
let accumulated = 0;
let wheel_accumulated = 0;

/** Pointer angle around the dial centre in degrees, clockwise-positive on screen (y grows downwards). */
function pointer_angle(event: PointerEvent): number {
 const bounds = dial.value!.getBoundingClientRect();
 return Math.atan2(event.clientY - (bounds.top + bounds.height / 2), event.clientX - (bounds.left + bounds.width / 2)) * 180 / Math.PI;
}

function start_drag(event: PointerEvent): void {
 if (event.pointerType === 'mouse' && event.button !== 0) return;
 event.preventDefault();
 try { dial.value!.setPointerCapture(event.pointerId); } catch { /* pointer already gone */ }
 dragging.value = true;
 last_angle = pointer_angle(event);
 accumulated = 0;
}

function drag(event: PointerEvent): void {
 if (!dragging.value) return;
 const next = pointer_angle(event);
 let delta = next - last_angle;
 if (delta > 180) delta -= 360;
 if (delta < -180) delta += 360;
 last_angle = next;
 accumulated += delta;
 while (accumulated >= DETENT_DEGREES) { accumulated -= DETENT_DEGREES; emit('detent', 'cw'); }
 while (accumulated <= -DETENT_DEGREES) { accumulated += DETENT_DEGREES; emit('detent', 'ccw'); }
}

function end_drag(): void { dragging.value = false; }

/** Scrolling over the dial turns it (down = clockwise, like ArrowDown) instead of scrolling the page. */
function wheel(event: WheelEvent): void {
 event.preventDefault();
 const unit = event.deltaMode === 1 ? 16 : event.deltaMode === 2 ? 400 : 1;
 wheel_accumulated += (event.deltaY || event.deltaX) * unit;
 while (wheel_accumulated >= WHEEL_UNITS_PER_DETENT) { wheel_accumulated -= WHEEL_UNITS_PER_DETENT; emit('detent', 'cw'); }
 while (wheel_accumulated <= -WHEEL_UNITS_PER_DETENT) { wheel_accumulated += WHEEL_UNITS_PER_DETENT; emit('detent', 'ccw'); }
}

onMounted(() => dial.value?.addEventListener('wheel', wheel, { passive: false }));
onBeforeUnmount(() => dial.value?.removeEventListener('wheel', wheel));
</script>
