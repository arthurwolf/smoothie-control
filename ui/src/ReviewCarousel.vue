<template>
    <div class="review-carousel" role="region" aria-label="Machine configuration previews">
        <div ref="board" class="variant-board" :style="boardStyle" @wheel.self="onBackgroundWheel">
            <div v-if="!variants" class="stage">
                <p class="stage-message" role="status">{{ error || 'Comparing machine configurations…' }}</p>
            </div>
            <article v-for="item in visible" :key="item.index" class="variant-card" :data-selected="item.index === index"
                @pointerdown.capture="selectPreview(item.index)" @focusin="selectPreview(item.index)">
                <LivePreview :ref="node => storePreview(item.index, node)" :screen="screen" :display="display"
                    :drawing="drawing && item.index === index" :mode="mode" :config="item.variant.configs[0]"
                    :inactive="locked && item.index !== index" @ready="recordReady(item.index, $event)"
                    @changed="drawingChanged(item.index, $event)" @background-wheel="onBackgroundWheel">
                    <template #caption>
                        <button v-if="variants!.length > 1" class="variant-choice" type="button" :aria-pressed="item.index === index"
                            :aria-label="'Select variant ' + (item.index + 1) + ' for feedback'" @click="selectPreview(item.index)">
                            {{ item.index === index ? 'Selected for feedback' : 'Select for feedback' }}
                        </button>
                        <span v-if="mode === 'disconnected'">Disconnected</span>
                        <span v-else class="carousel-configs">
                            <span v-for="config in item.variant.configs" :key="config.id" :title="config.id + '/config.ini'">{{ config.label }}</span>
                        </span>
                        <span v-if="item.variant.error" class="carousel-error">Comparison failed. {{ item.variant.error }}</span>
                    </template>
                </LivePreview>
            </article>
        </div>
        <div v-if="variants && variants.length > 1" class="variant-navigation">
            <button class="carousel-arrow" type="button" aria-label="Previous machine variant" @click="step(-1)">
                <IconChevronLeft :size="19" />
            </button>
            <span class="carousel-position" aria-live="polite">{{ visibleRange }} of {{ variants.length }} variants</span>
            <button class="carousel-arrow" type="button" aria-label="Next machine variant" @click="step(1)">
                <IconChevronRight :size="19" />
            </button>
            <button v-if="automatic.count > 1" class="action view-toggle" type="button" :aria-pressed="singleView" @click="singleView = !singleView">
                <IconFocus2 v-if="!singleView" :size="16" /><IconLayoutGrid v-else :size="16" />
                {{ singleView ? 'Compare variants' : 'Single preview' }}
            </button>
        </div>
    </div>
</template>

<script setup lang="ts">
import { computed, onBeforeUnmount, onMounted, ref, shallowRef, type ComponentPublicInstance } from 'vue';
import { IconChevronLeft, IconChevronRight, IconFocus2, IconLayoutGrid } from '@tabler/icons-vue';
import type { DisplayPreset } from '@smoothie-control/browser-platform/displays';
import LivePreview from './LivePreview.vue';
import type { PreviewMode, Screen } from './model';
import { compareReviewConfigs, type ReviewVariant } from './review_comparison';
import { fitPreviewLayout } from './review_layout';

const props = defineProps<{ screen: Screen; display: DisplayPreset; drawing: boolean; mode: PreviewMode; locked: boolean }>();
const emit = defineEmits<{ ready: [boolean]; changed: [boolean]; blocked: [] }>();
const board = ref<HTMLElement>();
const width = ref(0);
const height = ref(0);
const index = ref(0);
const singleView = ref(false);
const variants = shallowRef<ReviewVariant[]>();
const error = ref('');
const controller = new AbortController();
const previews = new Map<number, InstanceType<typeof LivePreview>>();
const ready = new Set<number>();
const preview = () => previews.get(index.value);
let observer: ResizeObserver | undefined;
let lastWheel = -Infinity;

const automatic = computed(() => fitPreviewLayout(width.value, height.value, props.display, variants.value?.length ?? 0));
const layout = computed(() => singleView.value ? { columns: 1, rows: 1, count: 1 } : automatic.value);
const boardStyle = computed(() => ({
    gridTemplateColumns: `repeat(${layout.value.columns}, minmax(0, 1fr))`,
    gridTemplateRows: `repeat(${layout.value.rows}, minmax(0, 1fr))`,
}));
const page = computed(() => Math.floor(index.value / layout.value.count));
const first = computed(() => page.value * layout.value.count);
const visible = computed(() => (variants.value ?? []).slice(first.value, first.value + layout.value.count)
    .map((variant, offset) => ({ variant, index: first.value + offset })));
const visibleRange = computed(() => visible.value.length === 1 ? String(first.value + 1)
    : `${first.value + 1}–${first.value + visible.value.length}`);

/** Keep the selected variant mounted and scope feedback to its own runtime. */
function selectPreview(target: number): void {
    if (target === index.value) return;
    if (props.locked) {
        emit('blocked');
        return;
    }
    index.value = target;
    emit('ready', ready.has(target));
}

/** The carousel controls page through previews while keeping verdict shortcuts separate. */
function step(direction: number): void {
    const total = variants.value?.length ?? 0;
    if (total < 2) return;
    if (layout.value.count >= total) {
        selectPreview((index.value + total + direction) % total);
        return;
    }
    const count = layout.value.count;
    const pages = Math.ceil(total / count);
    selectPreview(((page.value + pages + direction) % pages) * count);
}

/** Keep wheel scrolling inside the rendered screen separate from carousel navigation. */
function onBackgroundWheel(event: WheelEvent): void {
    if ((variants.value?.length ?? 0) < 2 || event.ctrlKey) return;
    const delta = Math.abs(event.deltaY) >= Math.abs(event.deltaX) ? event.deltaY : event.deltaX;
    if (!delta) return;
    event.preventDefault();
    const now = performance.now();
    if (now - lastWheel > 220) step(Math.sign(delta));
    lastWheel = now;
}

function recordReady(id: number, value: boolean): void {
    if (value) ready.add(id);
    else ready.delete(id);
    if (index.value === id) emit('ready', value);
}

function storePreview(id: number, node: Element | ComponentPublicInstance | null): void {
    if (node) previews.set(id, node as InstanceType<typeof LivePreview>);
    else {
        previews.delete(id);
        ready.delete(id);
    }
}

function drawingChanged(id: number, value: boolean): void {
    if (id === index.value) emit('changed', value);
}

onMounted(() => {
    observer = new ResizeObserver(([entry]) => {
        width.value = entry!.contentRect.width;
        height.value = entry!.contentRect.height;
    });
    observer.observe(board.value!);
    if (props.mode === 'disconnected') {
        variants.value = [{ configs: [] }];
        return;
    }
    void compareReviewConfigs({ screen: props.screen, display: props.display, signal: controller.signal }).then(result => {
        if (!controller.signal.aborted) variants.value = result;
    }).catch(reason => {
        if (!controller.signal.aborted) error.value = String(reason);
    });
});
onBeforeUnmount(() => {
    observer?.disconnect();
    controller.abort();
});

defineExpose({
    evidence: () => preview()?.evidence(),
    drawingData: () => preview()?.drawingData(),
    clearDrawing: () => preview()?.clearDrawing(),
    visibleRoute: () => preview()?.visibleRoute(),
    sampleId: () => preview()?.sampleId(),
});
</script>
