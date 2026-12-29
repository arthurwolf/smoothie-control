<template>
    <div ref="stage" class="stage" :inert="inactive" @wheel.self="emit('backgroundWheel', $event)">
        <p v-if="!ready" class="stage-message">{{ diagnostic || 'Opening live preview…' }}</p>
        <div class="frame-space" :style="{ width: display.width * scale + 'px', height: display.height * scale + 'px' }">
            <div class="device" :class="{ round: display.shape === 'round' }" :style="deviceStyle">
                <div ref="surface" class="runtime-surface runtime-scene" :class="{ round: display.shape === 'round' }" />
                <canvas ref="overlay" class="drawing" :class="{ active: drawing }" :width="display.width" :height="display.height"
                    :aria-label="drawing ? 'Draw on the screen' : undefined"
                    @pointerdown="startStroke" @pointermove="moveStroke" @pointerup="endStroke" @pointercancel="endStroke" />
            </div>
        </div>
    </div>
    <div class="variant-caption"><slot name="caption" /></div>
    <div class="preview-foot">
        <span>{{ display.label }} · {{ display.width }} × {{ display.height }} · {{ Math.round(scale * 100) }}%</span>
        <button v-if="activePath && activePath !== screen.route" class="text-button" type="button" @click="load">
            Reset preview · {{ activePath }}
        </button>
        <span v-else-if="diagnostic && ready" role="status">{{ diagnostic }}</span>
        <span v-else>{{ ready ? 'Live browser preview' : 'Loading preview' }}</span>
    </div>
</template>

<script setup lang="ts">
import { computed, onMounted, onBeforeUnmount, ref } from 'vue';
import type { DisplayPreset } from '@smoothie-control/browser-platform/displays';
import { captureScene } from './evidence';
import type { PreviewMode, Screen } from './model';
import { mountRuntime } from './runtime';
import type { ReviewConfig } from './review_configs';

const props = defineProps<{ screen: Screen; display: DisplayPreset; drawing: boolean; mode: PreviewMode; inactive?: boolean; config?: ReviewConfig }>();
const emit = defineEmits<{ ready: [boolean]; changed: [boolean]; backgroundWheel: [WheelEvent] }>();
const stage = ref<HTMLElement>();
const surface = ref<HTMLElement>();
const overlay = ref<HTMLCanvasElement>();
const ready = ref(false);
const diagnostic = ref('');
const activePath = ref<string>();
const sampleId = ref<string>();
const scale = ref(1);
const deviceStyle = computed(() => ({
    width: props.display.width + 'px', height: props.display.height + 'px',
    transform: 'scale(' + scale.value + ')',
}));
let observer: ResizeObserver | undefined;
let controller: AbortController | undefined;
let pointer: number | undefined;
let marked = false;

function load(): void {
    controller?.abort();
    const next = new AbortController();
    controller = next;
    ready.value = false;
    diagnostic.value = '';
    sampleId.value = undefined;
    emit('ready', false);
    void mountRuntime({
        surface: surface.value!, screen: props.screen, display: props.display, mode: props.mode, config: props.config, signal: next.signal,
        onFrame(path, sample) {
            activePath.value = path;
            sampleId.value = sample;
            if (ready.value) return;
            ready.value = true;
            emit('ready', true);
        },
        report(message) { diagnostic.value = message; },
    }).catch(error => {
        if (!next.signal.aborted) diagnostic.value = error instanceof Error ? error.message : String(error);
    });
}

function point(event: PointerEvent): [number, number] {
    const rect = overlay.value!.getBoundingClientRect();
    return [(event.clientX - rect.left) / scale.value, (event.clientY - rect.top) / scale.value];
}
function startStroke(event: PointerEvent): void {
    if (!props.drawing || pointer !== undefined || event.button !== 0) return;
    const canvas = overlay.value!;
    const ink = canvas.getContext('2d')!;
    pointer = event.pointerId;
    canvas.setPointerCapture(pointer);
    const [x, y] = point(event);
    ink.strokeStyle = '#ffae4d';
    ink.lineJoin = 'round';
    ink.lineCap = 'round';
    ink.lineWidth = Math.max(2, 3 / scale.value);
    ink.beginPath();
    ink.moveTo(x, y);
    ink.lineTo(x + 0.1, y + 0.1);
    ink.stroke();
    marked = true;
    emit('changed', true);
}
function moveStroke(event: PointerEvent): void {
    if (pointer !== event.pointerId) return;
    const ink = overlay.value!.getContext('2d')!;
    const [x, y] = point(event);
    ink.lineTo(x, y);
    ink.stroke();
    ink.beginPath();
    ink.moveTo(x, y);
}
function endStroke(event: PointerEvent): void {
    if (pointer === event.pointerId) pointer = undefined;
}
function clearDrawing(): void {
    const canvas = overlay.value!;
    canvas.getContext('2d')!.clearRect(0, 0, canvas.width, canvas.height);
    marked = false;
    emit('changed', false);
}
function evidence(): Promise<string> {
    return captureScene(surface.value!);
}
function drawingData(): string | undefined {
    return marked ? overlay.value!.toDataURL() : undefined;
}

onMounted(() => {
    observer = new ResizeObserver(([entry]) => {
        const area = entry!.contentRect;
        scale.value = Math.max(0.05, Math.min(4, (area.width - 24) / props.display.width, (area.height - 24) / props.display.height));
    });
    observer.observe(stage.value!);
    load();
});
onBeforeUnmount(() => {
    observer?.disconnect();
    controller?.abort();
});
defineExpose({ evidence, drawingData, clearDrawing, visibleRoute: () => activePath.value, sampleId: () => sampleId.value });
</script>
