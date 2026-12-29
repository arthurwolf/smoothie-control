<template>
    <section class="city" role="tabpanel" aria-label="City improvements">
        <p v-if="error" class="error" role="alert">{{ error }} <button v-if="!data" @click="load">Retry</button></p>
        <p v-if="!data && !error">Loading City comparisons…</p>
        <template v-if="data">
            <div class="tools">
                <select v-model="family" aria-label="Interface" @change="filterChanged">
                    <option value="">All interfaces</option><option v-for="name in families" :key="name">{{ name }}</option>
                </select>
                <select v-model="machine" aria-label="Machine" @change="filterChanged">
                    <option value="">All machines</option><option v-for="name in machines" :key="name">{{ name }}</option>
                </select>
                <select v-model="filter" aria-label="Verdict" @change="filterChanged">
                    <option value="">All verdicts</option><option value="pending">Pending</option>
                    <option v-for="(label, value) in verdictLabels" :key="value" :value="value">{{ label }}</option>
                </select>
                <input v-model="query" type="search" aria-label="Search improvements" placeholder="Search number, page or task" @input="filterChanged" />
                <button @click="reset">Reset</button>
                <span class="stats">{{ count('good') }} good · {{ count('bad') }} bad · {{ count('later') }} later · {{ count('pending') }} pending</span>
            </div>
            <div v-if="item" class="study">
                <div class="visuals">
                    <div class="tools">
                        <button aria-label="Previous comparison" @click="advance(-1)">‹</button>
                        <select :value="item.key" class="picker" aria-label="Comparison" @change="choose(($event.target as HTMLSelectElement).value)">
                            <option v-for="row in rows" :key="row.key" :value="row.key">#{{ row.number }} · {{ row.title }} · {{ row.width }} × {{ row.height }}</option>
                        </select>
                        <button aria-label="Next comparison" @click="advance(1)">›</button>
                        <span>{{ rows.indexOf(item) + 1 }} / {{ rows.length }}</span>
                    </div>
                    <div class="heading">
                        <div><small>{{ item.family }} / {{ item.machine }} / {{ item.screen }}</small><h2>{{ item.title }}</h2></div>
                        <div class="tools">
                            <button v-for="size in sizes" :key="size.key" :aria-pressed="size.key === item.key" @click="switchSize(size.key)">{{ size.width }} × {{ size.height }}</button>
                        </div>
                    </div>
                    <div class="tools hint">
                        <span>{{ comparisonError || 'Hover over Proposed to highlight changes on both screens.' }}</span>
                        <button type="button" class="pin" :aria-pressed="pinned" @click="pinned = !pinned">{{ pinned ? 'Unpin highlights' : 'Pin highlights' }}</button>
                    </div>
                    <div :key="item.key" ref="pictures" class="pictures" :class="{ pinned }">
                        <button v-for="side in sides" :key="side" class="picture" @click="zoom(side)">
                            <strong>{{ caption(side) }}</strong>
                            <span class="frame">
                                <img :src="src(side)" :width="item.width" :height="item.height" :alt="caption(side) + ' · ' + item.title" @load="compare" @error="failed" />
                                <CityHighlights :boxes="regions" :width="item.width" :height="item.height" />
                            </span>
                        </button>
                    </div>
                    <div v-if="item.steps" class="tools">
                        Optional wizard
                        <button v-for="n in item.steps" :key="n" @click="zoom('step' + n)">Step {{ n }}</button>
                    </div>
                    <div class="explanation">
                        <p v-for="(text, i) in item.story" :key="i"><strong>{{ ['At the panel', 'What gets in the way', 'Proposed change'][i] }}</strong>{{ text }}</p>
                    </div>
                </div>
                <aside>
                    <div class="heading"><h3>Review this size</h3><span>{{ verdictLabels[latest.get(item.key)!] ?? 'Pending' }}</span></div>
                    <p>Rate the proposed change against the current screen. Each size has separate feedback.</p>
                    <Textarea id="city-note" v-model="note" unstyled rows="5" aria-label="City review note" maxlength="20000" :disabled="saving" placeholder="Type anywhere to start a note…" @keydown="composer" />
                    <button :disabled="saving || !note.trim()" @click="save()">Save note ↵</button>
                    <small>Ctrl+Enter adds a line. Esc leaves the note.</small>
                    <div class="votes">
                        <button v-for="vote in votes" :key="vote.key" :class="vote.key" :disabled="saving" @click="save(vote.key)">{{ vote.label }}</button>
                        <button :disabled="saving" @click="advance(1)">↑ Skip</button>
                    </div>
                    <p aria-live="polite">{{ message }}</p>
                    <h3>Feedback · {{ history.length }}</h3>
                    <article v-for="event in history" :key="event.id">
                        <small>{{ new Date(event.at).toLocaleString() }} · {{ event.verdict ? verdictLabels[event.verdict] : 'Note' }}</small>
                        <p>{{ event.note }}</p>
                    </article>
                </aside>
            </div>
            <p v-else class="empty">No comparisons match this selection. <button @click="reset">Show all</button></p>
        </template>
        <dialog ref="viewer" @click.self="viewer?.close()">
            <template v-if="item && enlarged">
                <div class="tools">
                    <button v-for="side in pages" :key="side" :aria-pressed="side === enlarged" @click="enlarged = side">{{ caption(side) }}</button>
                    <template v-if="sides.includes(enlarged)"><button type="button" class="pin" :aria-pressed="pinned" @click="pinned = !pinned">{{ pinned ? 'Unpin highlights' : 'Pin highlights' }}</button></template>
                    <button @click="viewer?.close()">Close · Esc</button>
                </div>
                <div class="expanded" :class="{ pinned, proposed: enlarged === 'proposal' }" @click="viewer?.close()">
                    <img :key="enlarged" :src="src(enlarged)" :alt="caption(enlarged)" />
                    <CityHighlights v-if="sides.includes(enlarged)" :boxes="regions" :width="item.width" :height="item.height" />
                </div>
            </template>
        </dialog>
    </section>
</template>
<script setup lang="ts">
import { watch, computed, onMounted, onBeforeUnmount, ref, shallowRef } from 'vue';
import CityHighlights from './CityHighlights.vue';
import { comparePanels, type ChangeBox } from './city_changes';
import Textarea from 'primevue/textarea';
import { verdictLabels, type ReviewStatus, type Verdict } from './model';
import { loadCity, saveCity, type CityData, type CityEvent } from './services/city';

const data = shallowRef<CityData>();
const events = ref<CityEvent[]>([]);
const family = ref(''), machine = ref(''), filter = ref(''), query = ref(''), key = ref('');
const message = ref(''), error = ref(''), saving = ref(false);
const viewer = ref<HTMLDialogElement>(), enlarged = ref('');
const sides = ['current', 'proposal'];
const votes: {key: Verdict; label: string}[] = [
    {key:'bad', label:'← Bad'}, {key:'good', label:'Good →'}, {key:'later', label:'↓ Review later'},
];
const cases = computed(() => data.value?.cases ?? []);
const families = computed(() => [...new Set(cases.value.map(c => c.family))]);
const machines = computed(() => [...new Set(cases.value.map(c => c.machine))]);
const latest = computed(() => {
    const map = new Map<string, Verdict>();
    for (const e of events.value) if (e.verdict) map.set(e.key, e.verdict);
    return map;
});
const rows = computed(() => {
    const search = query.value.trim().toLowerCase();
    return cases.value.filter(c =>
        (!family.value || family.value === c.family) && (!machine.value || machine.value === c.machine) &&
        (!filter.value || filter.value === (latest.value.get(c.key) ?? 'pending')) &&
        (!search || [c.key, '#' + c.number, c.title, c.screen, ...c.story].join(' ').toLowerCase().includes(search)));
});
const item = computed(() => rows.value.find(c => c.key === key.value) ?? rows.value[0]);
const pinned = ref(false);
const pictures = ref<HTMLDivElement>();
const regions = shallowRef<ChangeBox[]>([]);
const comparisonError = ref('');
watch(() => item.value?.key, () => {
    regions.value = [];
    comparisonError.value = '';
});

/** Never leave a previous comparison marked while the next pictures load. */
function failed(): void {
    regions.value = [];
    comparisonError.value = 'Cannot compare these images. Reload the page to retry.';
}

/** Whichever image finishes last triggers comparison of the mounted pair. */
function compare(): void {
    const [current, proposal] = pictures.value?.querySelectorAll('img') ?? [];
    if (!current?.naturalWidth || !proposal?.naturalWidth || !current.complete || !proposal.complete || regions.value.length) return;
    try {
        regions.value = comparePanels(current, proposal);
        comparisonError.value = regions.value.length ? '' : 'No visible changes detected.';
    } catch { failed(); }
}
const sizes = computed(() => cases.value.filter(c => c.number === item.value?.number));
const history = computed(() => events.value.filter(e => e.key === item.value?.key).reverse());
const draftKey = computed(() => 'city-draft/' + data.value?.release + '/' + item.value?.key);
const drafts = ref<Record<string,string>>({});
const note = computed({
    get: () => drafts.value[draftKey.value] ?? sessionStorage.getItem(draftKey.value) ?? '',
    set: (value: string) => {
        drafts.value[draftKey.value] = value;
        if (value) sessionStorage.setItem(draftKey.value, value);
        else sessionStorage.removeItem(draftKey.value);
    },
});
const pages = computed(() => sides.concat(Array.from({length:item.value?.steps ?? 0}, (_, i) => 'step' + (i+1))));
const counts = computed(() => {
    const totals: Record<ReviewStatus, number> = {good:0, bad:0, later:0, pending:0};
    for (const row of cases.value) totals[latest.value.get(row.key) ?? 'pending']++;
    return totals;
});
/** Keep the totals independent of the current search and selection. */
const count = (value: ReviewStatus): number => counts.value[value];
const src = (side: string) => './api/city/' + data.value?.release + '/' + item.value?.key + '/' + side;
const caption = (side: string) => side === 'current' ? 'Current' : side === 'proposal' ? 'Proposed' : 'Wizard · ' + side.slice(4);

/** Use a stable deep link and leave other screen links alone. */
function choose(value: string): void {
    key.value = value;
    enlarged.value = '';
    message.value = '';
    if (location.hash.startsWith('#city')) window.history.replaceState(null, '', '#city/' + value);
}
/** Keep the selected item when it still passes the filters. */
function filterChanged(): void { choose(item.value?.key ?? ''); }
/** Reveal all rows including previously rated comparisons. */
function reset(): void { family.value = machine.value = filter.value = query.value = ''; filterChanged(); }
/** Switch to a sibling even when its verdict differs. */
function switchSize(value: string): void {
    if (!rows.value.some(c => c.key === value)) filter.value = '';
    choose(value);
}
/** Move one place without writing feedback. */
function advance(delta: number): void {
    if (!item.value) return;
    const list = rows.value;
    choose(list[(list.indexOf(item.value) + delta + list.length) % list.length]!.key);
}
/** Start on the requested size or the first unrated item. */
function restore(): void {
    if (!location.hash.startsWith('#city')) return;
    const id = location.hash.split('/')[1];
    if (id && !rows.value.some(c => c.key === id)) reset();
    const row = cases.value.find(c => c.key === id) ?? cases.value.find(c => !latest.value.has(c.key)) ?? cases.value[0];
    if (row) choose(row.key);
}
/** Load only when this tab opens. */
async function load(): Promise<void> {
    error.value = '';
    try {
        data.value = await loadCity();
        events.value = data.value.events;
        restore();
    } catch (e) { error.value = String(e); }
}
/** Save against the captured case even if navigation changes while awaiting MongoDB. */
async function save(verdict?: Verdict): Promise<void> {
    if (!item.value || !data.value || saving.value || (!verdict && !note.value.trim())) return;
    const row = item.value, draft = draftKey.value, list = rows.value, index = list.indexOf(row);
    const input = { id: crypto.randomUUID(), release: data.value.release, key: row.key, note: note.value, verdict };
    saving.value = true;
    error.value = '';
    try {
        const event = await saveCity(input);
        drafts.value[draft] = '';
        sessionStorage.removeItem(draft);
        const same = row.key === item.value?.key;
        events.value.push(event);
        if (!same) return;
        if (verdict) {
            const visible = new Set(rows.value);
            const order = list.slice(index+1).concat(list.slice(0,index)).filter(c => visible.has(c));
            const next = order.find(c => !latest.value.has(c.key)) ?? order[0];
            if (next) choose(next.key);
        }
        message.value = 'Saved #' + row.number + ' · ' + row.width + ' × ' + row.height;
    } catch (e) { error.value = String(e); }
    finally { saving.value = false; }
}
/** Enlarged views never cast a vote. */
function zoom(side: string): void { enlarged.value = side; viewer.value?.showModal(); }
/** Preserve cursor keys while editing a note. */
function composer(e: KeyboardEvent): void {
    if (e.isComposing) return;
    const field = e.target as HTMLTextAreaElement;
    if (e.key === 'Escape') field.blur();
    if (e.key !== 'Enter' || e.shiftKey) return;
    e.preventDefault();
    if (e.ctrlKey || e.metaKey) {
        field.setRangeText('\n', field.selectionStart, field.selectionEnd, 'end');
        note.value = field.value;
    } else if (!e.repeat) void save();
}
/** Mirror the existing screen review shortcuts outside text and filter controls. */
function keyboard(e: KeyboardEvent): void {
    if (e.defaultPrevented || e.isComposing || e.ctrlKey || e.metaKey || e.altKey || !item.value || saving.value) return;
    if (viewer.value?.open) {
        if (e.key === 'ArrowLeft' || e.key === 'ArrowRight') {
            e.preventDefault();
            enlarged.value = e.key === 'ArrowLeft' ? 'current' : 'proposal';
        }
        return;
    }
    if ((e.target as Element)?.closest?.('input,textarea,select,[contenteditable=true]')) return;
    const verdict: Record<string,Verdict> = { ArrowLeft:'bad', ArrowRight:'good', ArrowDown:'later' };
    if (e.key === 'ArrowUp' || verdict[e.key]) {
        e.preventDefault();
        if (!e.repeat) e.key === 'ArrowUp' ? advance(1) : void save(verdict[e.key]);
    } else if (e.key.length === 1 && e.key.trim()) {
        e.preventDefault();
        note.value += e.key;
        document.getElementById('city-note')?.focus();
    }
}
onMounted(() => { window.addEventListener('keydown', keyboard); window.addEventListener('hashchange', restore); void load(); });
onBeforeUnmount(() => { window.removeEventListener('keydown', keyboard); window.removeEventListener('hashchange', restore); });
</script>
<style scoped>
.city { overflow:auto; padding:16px; }
.tools,.heading { display:flex; flex-wrap:wrap; align-items:center; gap:8px; }
.heading { justify-content:space-between; }
button,select,input,textarea { padding:8px 11px; border:1px solid #354953; background:var(--field); border-radius:6px; min-width:0; max-width:100%; }
button:hover,button[aria-pressed=true] { border-color:var(--accent); color:var(--accent); background:#253640 }
.stats { margin-left:auto; color:var(--muted) }
.study { display:grid; grid-template-columns:minmax(0,1fr) clamp(285px,23vw,370px); gap:18px; margin-top:16px; }
.visuals,aside { display:flex; flex-direction:column; gap:16px; min-width:0 }
.picker { flex:1; }
h2 { font-size:1.55rem; margin-top:4px }
small { color:var(--muted); overflow-wrap:anywhere }
.pictures,.votes { display:grid; grid-template-columns:repeat(2,minmax(0,1fr)); gap:10px; }
.picture { cursor:zoom-in; text-align:left; background:#0b0f13; padding:10px; display:flex; flex-direction:column; gap:12px; }
.picture strong { color:#f6cb90 }
.picture:last-child strong { color:#90dfc6 }
.frame { position:relative; width:100%; margin:auto; display:block }
.frame img { display:block; width:100%; height:auto }
.hint { color:var(--muted); justify-content:space-between; font-size:13px }
.pin { font-size:13px; padding:5px 10px }
.pictures:has(.picture:last-child:hover) svg,
.expanded.proposed:hover svg, .pinned svg { opacity:1 }
.explanation { display:grid; grid-template-columns:1fr 1fr 1.35fr; gap:20px; }
.explanation p,aside p { color:#c3d0d6; }
.explanation strong { display:block; margin-bottom:5px; color:var(--accent); }
aside { border:1px solid var(--line); background:var(--panel); padding:16px; border-radius:9px; gap:10px; align-self:start }
textarea { width:100%; resize:vertical; color:inherit; }
article { border-top:1px solid var(--line); padding-top:10px; white-space:pre-wrap; overflow-wrap:anywhere }
.votes .bad { background:#472932; color:#ffb6ba }
.votes .good { background:#183f35; color:#91e7bd }
.votes .later { background:#403726; color:#ffdd98 }
dialog { background:#101518; border:1px solid var(--line); padding:10px; width:96vw; max-width:96vw; color:inherit }
dialog::backdrop { background:#06090aea }
.expanded { position:relative; height:78vh; margin-top:10px; cursor:zoom-out }
dialog img { display:block; width:100%; height:100%; object-fit:contain }
@media(max-width:1050px){.study{grid-template-columns:1fr}.stats{margin:0}}
@media(max-width:700px){.explanation{grid-template-columns:1fr;gap:12px}.city{padding:10px}.picture{padding:4px}.tools select,.tools input{max-width:100%}.picker{width:120px}.pictures{gap:4px}}
</style>
