<template>
    <main class="shell">
        <header class="masthead">
            <div class="identity"><IconDeviceDesktopCheck :size="22" /><h1>Screen review</h1></div>
            <nav class="tabs" aria-label="Screen review views" role="tablist">
                <Button unstyled role="tab" :aria-selected="tab === 'review'" @click="switchTab('review')"><IconArrowsShuffle :size="17" /> Random review</Button>
                <Button unstyled role="tab" :aria-selected="tab === 'grid'" @click="switchTab('grid')"><IconTable :size="17" /> Screen grid</Button>
                <Button unstyled role="tab" :aria-selected="tab === 'city'" :disabled="busy || listening" @click="switchTab('city')">City improvements</Button>
            </nav>
            <section v-if="tab !== 'city'" class="progress-panel" aria-label="Review progress">
                <div class="progress-heading"><strong>{{ formatter.format(reviewed) }} / {{ formatter.format(total) }} reviewed</strong>
                    <span>{{ formatter.format(total - reviewed) }} remaining</span></div>
                <div class="progress-track" role="progressbar" :aria-valuenow="reviewed" :aria-valuemin="0"
                    :aria-valuemax="Math.max(total, 1)" :aria-valuetext="reviewed + ' reviewed out of ' + total">
                    <span class="good" :style="{ width: percent(tally.good) }" />
                    <span class="bad" :style="{ width: percent(tally.bad) }" />
                    <span class="later" :style="{ width: percent(tally.later) }" />
                </div>
                <div class="legend"><span><i class="good" />{{ formatter.format(tally.good) }} good</span>
                    <span><i class="bad" />{{ formatter.format(tally.bad) }} bad</span>
                    <span><i class="later" />{{ formatter.format(tally.later) }} review later</span>
                    <span><i />{{ formatter.format(total - reviewed - tally.later) }} pending</span></div>
            </section>
            <a class="export" :href="tab === 'city' ? './api/city/export' : './api/export'" aria-label="Export feedback" title="Export feedback"><IconDownload :size="17" /> <span>Export</span></a>
        </header>
        <CityReview v-if="tab === 'city'" />
        <p v-if="error && tab !== 'city'" class="error" role="alert">{{ error }} <button class="text-button" @click="load">Reload catalogue</button></p>
        <section v-show="tab === 'grid'" role="tabpanel" aria-label="Screen grid">
            <ScreenGrid :screens="screens" :status="status" @open="select" />
        </section>
        <section v-show="tab === 'review'" role="tabpanel" aria-label="Random review">
            <div v-if="active && display" class="workspace">
                <section class="preview">
                    <header class="case-heading">
                        <div><h2>{{ active.screen.title }}</h2><p :title="active.screen.path">{{ active.screen.path }}</p></div>
                        <span class="case-state" :class="status(active.screen, active.preset)">{{ verdictLabels[status(active.screen, active.preset) as Verdict] ?? 'Pending' }}</span>
                        <div class="preview-mode" role="group" aria-label="Machine preview mode">
                            <Button v-for="(label, mode) in previewModeLabels" :key="mode" unstyled class="action"
                                :aria-pressed="previewMode === mode" :disabled="busy || listening"
                                @click="changePreviewMode(mode)">{{ label }}</Button>
                        </div>
                    </header>
                    <ReviewCarousel :key="key(active.screen, active.preset) + ':' + active.screen.sha256 + ':' + previewMode + ':' + display.width + 'x' + display.height" ref="preview"
                        :screen="active.screen" :display="display" :drawing="drawing" :mode="previewMode" :locked="busy || listening || !!note.trim() || hasDrawing"
                        @blocked="notice = 'Save your current note or drawing before changing machine variants.'" @ready="ready = $event" @changed="hasDrawing = $event" />
                    <footer v-if="layout" class="viewport-controls" aria-label="Review viewport size">
                        <span><strong>{{ layout.label }}</strong> · {{ display.width }} × {{ display.height }}</span>
                        <label v-for="slider in sliders" :key="slider.axis">
                            {{ slider.label }}
                            <input type="range" :min="slider.range[0]" :max="slider.range[1]" :value="display[slider.axis]"
                                :aria-valuetext="display[slider.axis] + ' pixels'" :disabled="sizeLocked"
                                @change="resizeViewport(slider.axis, $event)" />
                        </label>
                        <button v-if="active.dimensions" class="action" type="button" :disabled="sizeLocked"
                            @click="setDimensions()">Reset size</button>
                    </footer>
                    <section v-if="active.screen.notes" class="screen-notes" aria-label="About this screen">
                        <p>{{ active.screen.notes.description }}</p>
                        <h3>How to get here <small>screen &gt; [control used] screen</small></h3>
                        <ul><li v-for="path in active.screen.notes.paths" :key="path">{{ path }}</li></ul>
                    </section>
                </section>
                <aside class="notes">
                    <div class="review-actions">
                        <label class="queue-switch"><input type="checkbox" role="switch" :checked="laterOnly"
                        :disabled="loading || busy || listening || !!note.trim() || hasDrawing" @change="toggleQueue" /> Review later only</label>
                        <div class="verdicts">
                            <Button unstyled class="action" :disabled="loading || busy || listening"
                                aria-keyshortcuts="ArrowUp" @click="skip"><kbd>↑</kbd> Skip</Button>
                            <Button unstyled class="action bad" :disabled="busy || listening"
                                @click="save('bad')"><kbd>←</kbd> Mark bad</Button>
                            <Button unstyled class="action later" :disabled="busy || listening"
                                @click="save('later')"><kbd>↓</kbd> Review later</Button>
                            <Button unstyled class="action good" :disabled="busy || listening"
                                @click="save('good')">Mark good <kbd>→</kbd></Button>
                        </div>
                    </div>
                    <h2>Review notes</h2>
                    <label for="note">What should change?</label>
                    <Textarea unstyled id="note" v-model="note" rows="4" maxlength="20000"
                        placeholder="Type anywhere to start a note…" :disabled="busy" @keydown="composerKey" />
                    <div class="shortcut"><kbd>Enter</kbd> saves · <kbd>Ctrl</kbd> + <kbd>Enter</kbd> adds a line</div>
                    <label class="note-scope"><input v-model="crossScreen" type="checkbox" /> Applies across screens</label>
                    <div class="note-tools">
                        <Button unstyled class="action" :disabled="busy" @click="dictate"><IconMicrophone :size="16" />{{ listening ? 'Stop dictation' : 'Dictate' }}</Button>
                        <Button unstyled class="action" :aria-pressed="drawing" :disabled="busy || !ready"
                            @click="drawing = !drawing"><IconPencil :size="16" />{{ drawing ? 'Done drawing' : 'Draw' }}</Button>
                        <Button v-if="hasDrawing" unstyled class="action" :disabled="busy" @click="preview?.clearDrawing()">Clear drawing</Button>
                    </div>
                    <Button unstyled class="action save" :disabled="busy || listening || (!note.trim() && !hasDrawing)" @click="save()">Save note</Button>
                    <div class="notice" role="status">{{ notice }}</div>
                    <div class="history">
                        <h3>Saved feedback</h3>
                        <p v-if="!history.length" class="quiet">No feedback for this screen version.</p>
                        <article v-for="event in history" :key="event.id">
                            <small>{{ dateFormatter.format(new Date(event.at)) }}<span v-if="event.verdict"> · {{ verdictLabels[event.verdict] }}</span><span v-if="event.previewMode"> · {{ previewModeLabels[event.previewMode] }}</span><span v-if="event.dimensions"> · {{ event.dimensions.width }} × {{ event.dimensions.height }}</span><span v-if="event.scope === 'cross-screen'"> · Cross-screen</span><span v-if="event.sha256 !== active.screen.sha256"> · Earlier version</span></small>
                            <p v-if="event.note">{{ event.note }}</p>
                            <a v-if="event.image" :href="event.image" target="_blank" rel="noopener">Screen image</a>
                            <a v-if="event.drawing" :href="event.drawing" target="_blank" rel="noopener">Drawing</a>
                        </article>
                    </div>
                </aside>
            </div>
            <div v-else class="empty-queue">
                <label class="queue-switch"><input type="checkbox" role="switch" :checked="laterOnly"
                :disabled="loading || busy || listening || !!note.trim() || hasDrawing" @change="toggleQueue" /> Review later only</label>
                <p class="empty">{{ loading ? 'Reading the screen catalogue…' : laterOnly ? 'No screen and layout pairs are marked Review later.' : screens.length ? 'No new pairs remain in this queue.' : 'No screens available.' }}</p>
            </div>
        </section>
        <ReviewDialogs :shortcuts="shortcutsOpen" :dictation="dictationOpen" :transcript="transcript"
            :status="dictationStatus" :can-stop="dictationStatus === 'Listening…'" :finished="!listening"
            @close-shortcuts="shortcutsOpen = false" @dictation-action="dictationAction" />
    </main>
</template>

<script setup lang="ts">
import { computed, nextTick, onBeforeUnmount, onMounted, ref } from 'vue';
import { IconDeviceDesktopCheck, IconDownload, IconMicrophone, IconPencil, IconArrowsShuffle, IconTable } from '@tabler/icons-vue';
import Button from 'primevue/button';
import Textarea from 'primevue/textarea';
import { reviewDisplay, validDimensions, verdictLayout, type PreviewDimensions } from './review_displays';
import { startDictation } from './dictation';
import ReviewCarousel from './ReviewCarousel.vue';
import CityReview from './CityReview.vue';
import ScreenGrid from './ScreenGrid.vue';
import ReviewDialogs from './ReviewDialogs.vue';
import { previewModeLabels, verdictLabels, type PreviewMode, type ReviewEvent, type ReviewInput, type ReviewStatus, type Screen, type Verdict } from './model';

type Selection = { screen: Screen; preset: string; dimensions?: PreviewDimensions };
const key = (screen: Pick<Screen, 'path'>, preset: string): string => screen.path + '\n' + preset;
const formatter = new Intl.NumberFormat();
const dateFormatter = new Intl.DateTimeFormat(undefined, { dateStyle: 'medium', timeStyle: 'short' });
type ReviewTab = 'review' | 'grid' | 'city';
const tab = ref<ReviewTab>(location.hash.startsWith('#city') ? 'city' : 'review');

/** Preserve the live screen selection while reviewing City snapshots. */
function switchTab(next: ReviewTab): void {
    if (tab.value === next) return;
    tab.value = next;
    if (next === 'city') {
        shortcutsOpen.value = false;
        window.history.pushState(null, '', '#city');
        return;
    }
    if (!active.value && next === 'review') random(false, true);
    if (location.hash.startsWith('#city')) {
        syncScreenLink(active.value, true);
    }
}
const laterOnly = ref(false);
const previewMode = ref<PreviewMode>('connected');
const screens = ref<Screen[]>([]);
const events = ref<ReviewEvent[]>([]);
const active = ref<Selection>();
const loading = ref(true);
const busy = ref(false);
const listening = ref(false);
const shortcutsOpen = ref(false);
const dictationOpen = ref(false);
const transcript = ref('');
const dictationStatus = ref('');
let shortcutUsed = false;
const drawing = ref(false);
const hasDrawing = ref(false);
const ready = ref(false);
const note = ref('');
const crossScreen = ref(false);
const error = ref('');
const notice = ref('');
const preview = ref<InstanceType<typeof ReviewCarousel>>();
let stopDictation: (() => void) | undefined;

const layout = computed(() => reviewDisplay(active.value?.preset));
const display = computed(() => layout.value && { ...layout.value, ...active.value?.dimensions });
const sizeLocked = computed(() => busy.value || listening.value || !!note.value.trim() || drawing.value || hasDrawing.value);
const sliders = computed(() => {
    const result: { axis: keyof PreviewDimensions; label: string; range: readonly [number, number] }[] = [];
    if (layout.value?.widthRange) result.push({ axis: 'width', label: layout.value.shape === 'round' ? 'Diameter' : 'Width', range: layout.value.widthRange });
    if (layout.value?.heightRange) result.push({ axis: 'height', label: 'Height', range: layout.value.heightRange });
    return result;
});

/** Keep the queue item stable and replace only the preview viewport. */
function setDimensions(dimensions?: PreviewDimensions): void {
    const selection = active.value;
    const type = layout.value;
    if (!selection || !type || sizeLocked.value || (dimensions && !validDimensions(type, dimensions))) return;
    if (dimensions?.width === type.width && dimensions.height === type.height) dimensions = undefined;
    if (selection.dimensions?.width === dimensions?.width && selection.dimensions?.height === dimensions?.height) return;
    ready.value = false;
    active.value = { ...selection, dimensions };
    syncScreenLink(active.value, true);
}

/** Apply the range control on commit so live machine variants only reload once per drag. */
function resizeViewport(axis: keyof PreviewDimensions, event: Event): void {
    if (!display.value) return;
    const value = Number((event.target as HTMLInputElement).value);
    const { width, height, shape } = display.value;
    setDimensions(shape === 'round' ? { width: value, height: value } : { width, height, [axis]: value });
}
const verdicts = computed(() => {
    const result = new Map<string, ReviewEvent>();
    for (const event of events.value) {
        const preset = verdictLayout(event.preset);
        if (event.verdict && preset) result.set(key(event, preset) + '\n' + event.sha256, event);
    }
    return result;
});
function status(screen: Screen, preset: string): ReviewStatus {
    return verdicts.value.get(key(screen, preset) + '\n' + screen.sha256)?.verdict ?? 'pending';
}
const total = computed(() => screens.value.reduce((sum, screen) => sum + screen.presets.length, 0));
const tally = computed(() => {
    const result = { good: 0, bad: 0, later: 0 };
    for (const screen of screens.value) for (const preset of screen.presets) {
        const verdict = status(screen, preset);
        if (verdict !== 'pending') result[verdict]++;
    }
    return result;
});
const reviewed = computed(() => tally.value.good + tally.value.bad);
const percent = (count: number): string => count && total.value ? 'max(2px, ' + (count / total.value * 100) + '%)' : '0';
const history = computed(() => events.value.filter(event => event.path === active.value?.screen.path &&
    reviewDisplay(event.preset)?.id === active.value?.preset).reverse());

/** Keep a shareable screen path and include a display only when it differs from the default. */
function syncScreenLink(selection: Selection | undefined, replace: boolean): void {
    const url = new URL(window.location.href);
    const path = selection?.screen.path.split('/').map(encodeURIComponent).join('/') ?? '';
    const query = new URLSearchParams();
    if (selection && selection.preset !== selection.screen.presets[0]) query.set('display', selection.preset);
    if (selection?.dimensions) {
        query.set('width', String(selection.dimensions.width));
        query.set('height', String(selection.dimensions.height));
    }
    url.hash = path + (query.size ? '?' + query : '');
    if (url.href === window.location.href) return;
    if (replace) window.history.replaceState(null, '', url);
    else window.history.pushState(null, '', url);
}

/** Resolve URL input through the catalogue, including the screen's supported displays. */
function linkedSelection(): Selection | undefined {
    const [path = '', query = ''] = window.location.hash.slice(1).split('?', 2);
    try {
        const screen = screens.value.find(screen => screen.path === decodeURIComponent(path));
        if (!screen) return undefined;
        const params = new URLSearchParams(query);
        const requested = reviewDisplay(params.get('display'))?.id;
        const preset = requested && screen.presets.includes(requested) ? requested : screen.presets[0];
        const type = reviewDisplay(preset);
        if (!type) return undefined;
        const dimensions = { width: Number(params.get('width')), height: Number(params.get('height')) };
        return { screen, preset, dimensions: validDimensions(type, dimensions) ? dimensions : undefined };
    } catch (error) {
        if (error instanceof URIError) return undefined;
        throw error;
    }
}

/** Restore an edited hash or a browser Back/Forward selection. */
function restoreScreenLink(): void {
    if (location.hash.startsWith('#city')) { tab.value = 'city'; return; }
    if (tab.value === 'city') tab.value = 'review';
    if (loading.value) return;
    const selection = linkedSelection();
    if (selection) openSelection(selection, true);
    else if (!active.value && !window.location.hash) random(false, true);
    syncScreenLink(active.value, true);
}

function assign(selection: Selection | undefined, replaceLink = false): void {
    const previous = active.value;
    if (previous?.screen.path !== selection?.screen.path || previous?.screen.sha256 !== selection?.screen.sha256 || previous?.preset !== selection?.preset) ready.value = false;
    active.value = selection;
    syncScreenLink(selection, replaceLink);
    note.value = '';
    crossScreen.value = false;
    drawing.value = false;
    hasDrawing.value = false;
    if (selection) preview.value?.clearDrawing();
}
function random(skipCurrent = false, replaceLink = false): boolean {
    const wanted = laterOnly.value ? 'later' : 'pending';
    const current = active.value;
    const queue = screens.value.flatMap(screen =>
        screen.presets.filter(preset => status(screen, preset) === wanted).map(preset => ({ screen, preset })));
    const other = queue.filter(item => item.screen.path !== current?.screen.path || item.preset !== current?.preset);
    if (skipCurrent && !other.length) return false;
    const candidates = other.length ? other : queue;
    assign(candidates[Math.floor(Math.random() * candidates.length)], replaceLink);
    return candidates.length > 0;
}
function skip(): void {
    if (!active.value || loading.value || busy.value || listening.value) return;
    if (note.value.trim() || hasDrawing.value) {
        notice.value = 'Save your current note or drawing before skipping.';
        return;
    }
    notice.value = random(true) ? '' : 'No other screen and layout pairs in this queue.';
}
function toggleQueue(event: Event): void {
    laterOnly.value = (event.target as HTMLInputElement).checked;
    random();
}
function select(screen: Screen, preset: string): void {
    openSelection({ screen, preset });
}

function openSelection(selection: Selection, replaceLink = false): void {
    if (busy.value || listening.value) return;
    const { screen, preset, dimensions } = selection;
    if (active.value?.screen.path !== screen.path || active.value?.screen.sha256 !== screen.sha256 || active.value?.preset !== preset ||
        active.value?.dimensions?.width !== dimensions?.width || active.value?.dimensions?.height !== dimensions?.height) {
        if (note.value.trim() || hasDrawing.value) {
            notice.value = 'Save your current note or drawing before opening another screen.';
            tab.value = 'review';
            return;
        }
        assign(selection, replaceLink);
    }
    if (laterOnly.value && status(screen, preset) !== 'later') laterOnly.value = false;
    tab.value = 'review';
}
async function load(): Promise<void> {
    if (busy.value || listening.value) return;
    loading.value = true;
    error.value = '';
    try {
        const response = await fetch('./api/catalogue');
        if (!response.ok) throw new Error('Could not read the screen catalogue.');
        const result = await response.json() as { screens: Screen[]; events: ReviewEvent[] };
        screens.value = result.screens;
        events.value = result.events;
        if (tab.value === 'city') return;
        const prior = active.value;
        const updated = prior && screens.value.find(screen => screen.path === prior.screen.path);
        if (prior && updated && (note.value.trim() || hasDrawing.value)) {
            if (prior.screen.sha256 !== updated.sha256) {
                active.value = { ...prior, screen: updated };
                hasDrawing.value = false;
                notice.value = 'Screen updated. Review the current preview before saving your draft.';
            }
        } else {
            const linked = linkedSelection();
            if (linked) openSelection(linked, true);
            else random(false, true);
            syncScreenLink(active.value, true);
        }
    } catch (reason) {
        error.value = reason instanceof Error ? reason.message : String(reason);
    } finally { loading.value = false; }
}

function changePreviewMode(mode: PreviewMode): void {
    if (mode === previewMode.value || busy.value || listening.value) return;
    if (note.value.trim() || hasDrawing.value) {
        notice.value = 'Save your current note or drawing before switching preview modes.';
        return;
    }
    previewMode.value = mode;
    ready.value = false;
    drawing.value = false;
    notice.value = '';
}

async function save(verdict?: Verdict): Promise<void> {
    const selection = active.value;
    if (!selection || busy.value || listening.value || loading.value) return;
    const value = note.value.trim();
    const ink = preview.value?.drawingData();
    if (!verdict && !value && !ink) return;
    busy.value = true;
    error.value = '';
    notice.value = '';
    try {
        const image = ready.value && (value || ink || (verdict === 'bad' || verdict === 'later')) ? await preview.value?.evidence() : undefined;
        const input: ReviewInput = {
            path: selection.screen.path, preset: selection.preset, sha256: selection.screen.sha256,
            verdict, note: value || undefined, drawing: ink, image, visibleRoute: preview.value?.visibleRoute(),
            previewMode: previewMode.value, sampleId: preview.value?.sampleId(),
            dimensions: display.value && { width: display.value.width, height: display.value.height },
            scope: value || ink ? (crossScreen.value ? 'cross-screen' : 'screen') : undefined,
        };
        const response = await fetch('./api/events', {
            method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(input),
        });
        const saved = await response.json() as ReviewEvent & { error?: string };
        if (!response.ok) throw new Error(saved.error ?? 'Feedback could not be saved.');
        events.value.push(saved);
        note.value = '';
        crossScreen.value = false;
        drawing.value = false;
        preview.value?.clearDrawing();
        if (verdict) random();
        notice.value = verdict === 'later' ? 'Saved for later review.' : verdict ? 'Marked ' + verdict + '.' : 'Note saved.';
        await nextTick();
        document.getElementById('note')?.blur();
    } catch (reason) {
        error.value = reason instanceof Error ? reason.message : String(reason);
    } finally { busy.value = false; }
}

function dictationAction(): void {
    if (!listening.value) {
        dictationOpen.value = false;
        return;
    }
    void dictate();
}
async function dictate(): Promise<void> {
    if (stopDictation) {
        stopDictation();
        stopDictation = undefined;
        return;
    }
    if (listening.value) return;
    listening.value = true;
    dictationOpen.value = true;
    shortcutsOpen.value = false;
    transcript.value = '';
    dictationStatus.value = 'Waiting for microphone…';
    try {
        stopDictation = await startDictation({
            update: text => { transcript.value = text; },
            stopping: () => { dictationStatus.value = 'Finishing transcript…'; },
            finish(result) {
                listening.value = false;
                stopDictation = undefined;
                if (result instanceof Error && !transcript.value) {
                    dictationStatus.value = result.message;
                    return;
                }
                const text = result instanceof Error ? transcript.value : result;
                if (text) {
                    note.value += (note.value ? ' ' : '') + text;
                    notice.value = result instanceof Error ? 'Partial dictation added to note.' : 'Dictation added to note.';
                } else notice.value = 'No speech detected.';
                dictationOpen.value = false;
                void nextTick(() => document.getElementById('note')?.focus());
            },
        });
        dictationStatus.value = 'Listening…';
    } catch (reason) {
        listening.value = false;
        dictationStatus.value = reason instanceof Error ? reason.message : String(reason);
    }
}
function composerKey(event: KeyboardEvent): void {
    if (event.key !== 'Enter' || event.isComposing || event.shiftKey) return;
    event.preventDefault();
    if (event.ctrlKey || event.metaKey) {
        const field = event.target as HTMLTextAreaElement;
        field.setRangeText('\n', field.selectionStart, field.selectionEnd, 'end');
        note.value = field.value;
    } else if (!event.repeat) void save();
}
const verdictKeys: Record<string, Verdict> = { ArrowLeft: 'bad', ArrowRight: 'good', ArrowDown: 'later' };
function keyboard(event: KeyboardEvent): void {
    if (event.isComposing) return;
    if (event.key === 'Escape' && (shortcutsOpen.value || (dictationOpen.value && !listening.value))) {
        event.preventDefault();
        shortcutsOpen.value = false;
        if (!listening.value) dictationOpen.value = false;
        return;
    }
    if (tab.value !== 'review' || !active.value || busy.value) return;
    if (event.key === 'Control' && !event.repeat && !dictationOpen.value) {
        shortcutUsed = false;
        shortcutsOpen.value = !shortcutsOpen.value;
        return;
    }
    if (event.ctrlKey && event.key !== 'Control') {
        shortcutUsed = true;
        shortcutsOpen.value = false;
        if (event.code === 'Space' && !event.altKey && !event.metaKey && !event.shiftKey) {
            event.preventDefault();
            if (!event.repeat) void dictate();
            return;
        }
    }
    if (event.defaultPrevented || listening.value) return;
    if (event.key === 'Escape' && !event.repeat && !event.ctrlKey && !event.altKey && !event.metaKey && !event.shiftKey) {
        event.preventDefault();
        changePreviewMode(previewMode.value === 'connected' ? 'disconnected' : 'connected');
        return;
    }
    const target = event.target instanceof Element ? event.target : null;
    if (target?.closest('input, textarea, select, [contenteditable=true]')) return;
    if (!event.ctrlKey && !event.altKey && !event.metaKey && !event.shiftKey && event.key === 'ArrowUp') {
        event.preventDefault();
        if (!event.repeat) skip();
        return;
    }
    if (!event.ctrlKey && !event.altKey && !event.metaKey && !event.shiftKey && Object.hasOwn(verdictKeys, event.key)) {
        event.preventDefault();
        if (!event.repeat) void save(verdictKeys[event.key]);
        return;
    }
    if (event.ctrlKey || event.altKey || event.metaKey || event.key.length !== 1 || (event.key === ' ' && target?.closest('button,a'))) return;
    event.preventDefault();
    note.value += event.key;
    document.getElementById('note')?.focus();
}
function releaseShortcut(event: KeyboardEvent): void {
    if (event.key === 'Control' && shortcutUsed) shortcutsOpen.value = false;
}
onMounted(() => {
    window.addEventListener('hashchange', restoreScreenLink);
    window.addEventListener('keydown', keyboard);
    window.addEventListener('keyup', releaseShortcut);
    void load();
});
onBeforeUnmount(() => {
    window.removeEventListener('hashchange', restoreScreenLink);
    window.removeEventListener('keydown', keyboard);
    window.removeEventListener('keyup', releaseShortcut);
    stopDictation?.();
});
</script>
