<template>
    <div class="grid-tools">
        <InputText v-model="query" type="search" aria-label="Filter screens" placeholder="Filter by screen title or file" />
        <select v-model="filter" aria-label="Filter by verdict">
            <option value="all">All screens</option><option value="remaining">Has pending layouts</option>
            <option value="later">Review later</option><option value="bad">Has flagged layouts</option><option value="complete">Fully reviewed</option>
        </select>
        <span>{{ rows.length.toLocaleString() }} screens</span>
    </div>
    <div ref="scroller" class="matrix-scroll" tabindex="0" aria-label="Screen and layout matrix" @scroll.passive="scroll">
        <table class="matrix">
            <thead><tr><th scope="col">Screen file</th>
                <th v-for="display in REVIEW_DISPLAYS" :key="display.id" scope="col">
                    {{ display.label }}<small>{{ display.width }} × {{ display.height }}</small>
                </th>
            </tr></thead>
            <tbody>
                <tr v-if="start > 0" aria-hidden="true"><td :colspan="REVIEW_DISPLAYS.length + 1" :style="{height: start * rowHeight + 'px'}" /></tr>
                <tr v-for="screen in visible" :key="screen.path" class="matrix-row">
                    <th scope="row"><strong :title="screen.title">{{ screen.title }}</strong><small :title="screen.path">{{ screen.path }}</small></th>
                    <td v-for="display in REVIEW_DISPLAYS" :key="display.id">
                        <button v-if="screen.presets.includes(display.id) && (filter !== 'later' || status(screen, display.id) === 'later')" type="button" class="matrix-cell"
                            :class="status(screen, display.id)"
                            :aria-label="screen.title + ', ' + display.label + ', ' + statusLabels[status(screen, display.id)]"
                            @click="emit('open', screen, display.id)">
                            {{ symbols[status(screen, display.id)] }}
                        </button>
                        <span v-else-if="!screen.presets.includes(display.id)" aria-label="Unsupported">—</span>
                    </td>
                </tr>
                <tr v-if="end < rows.length" aria-hidden="true"><td :colspan="REVIEW_DISPLAYS.length + 1" :style="{height: (rows.length - end) * rowHeight + 'px'}" /></tr>
            </tbody>
        </table>
        <p v-if="!rows.length" class="empty">No screens match these filters.</p>
    </div>
</template>
<script setup lang="ts">
import { computed, ref, watch } from 'vue';
import InputText from 'primevue/inputtext';
import { REVIEW_DISPLAYS } from './review_displays';
import { verdictLabels, type ReviewStatus, type Screen } from './model';

const props = defineProps<{ screens: Screen[]; status: (screen: Screen, preset: string) => ReviewStatus }>();
const emit = defineEmits<{ open: [Screen, string] }>();
const symbols = { good: '✓', bad: '!', later: '↓', pending: '·' };
const statusLabels = { ...verdictLabels, pending: 'Pending' };
const query = ref('');
const filter = ref('all');
const scroller = ref<HTMLElement>();
const rowHeight = 52;
const top = ref(0);
const rows = computed(() => {
    const term = query.value.trim().toLowerCase();
    return props.screens.filter(screen => {
        if (term && !(screen.title + ' ' + screen.path).toLowerCase().includes(term)) return false;
        if (filter.value === 'all') return true;
        const statuses = screen.presets.map(preset => props.status(screen, preset));
        if (filter.value === 'remaining') return statuses.includes('pending');
        if (filter.value === 'later') return statuses.includes('later');
        if (filter.value === 'bad') return statuses.includes('bad');
        return statuses.every(status => status === 'good' || status === 'bad');
    });
});
const start = computed(() => Math.max(0, Math.min(rows.value.length - 1, Math.floor(top.value / rowHeight) - 8)));
const end = computed(() => Math.min(rows.value.length, start.value + 65));
const visible = computed(() => rows.value.slice(start.value, end.value));
function scroll(): void { top.value = scroller.value?.scrollTop ?? 0; }
watch([query, filter], () => {
    if (scroller.value) scroller.value.scrollTop = 0;
    top.value = 0;
});
</script>
