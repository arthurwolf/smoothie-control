<template>
 <dialog ref="dialog" class="runtime-dialog ai-editor" aria-labelledby="ai-editor-title" @cancel.prevent="discard">
  <header class="editor-heading">
   <h2 id="ai-editor-title">Edit screen with AI</h2>
   <button type="button" class="icon-button" aria-label="Close editor" :disabled="busy==='save'" @click="discard"><IconX :size="18"/></button>
  </header>
  <div class="editor-body">
   <p v-if="session.stale_override" class="notice">This version has a stale saved edit. A new version starts from the base screen.</p>
   <template v-if="!saved">
    <label v-if="parameterized" class="field">Apply to
     <select :value="scope" :disabled="submitted || !!busy" @change="change_scope">
      <option value="current_version">This version · {{ parameter_label }}</option>
      <option value="all_versions">All versions</option>
     </select>
    </label>
    <p v-if="scope==='all_versions' && session.saved_override_count" class="notice">
     Affected saved overrides ({{ session.saved_override_count }}). These versions will display the updated shared screen.
    </p>
    <label class="field">What would you like to change?
     <textarea v-model="draft" rows="5" autofocus :readonly="busy==='save'"/>
    </label>
    <div class="disclosure">
     <p>Generation sends the screen YAML, display dimensions and shape, selected parameter values and your instruction to {{ session.primary }}.</p>
     <label class="check-field"><input v-model="share" type="checkbox"/> I approve sharing this source and instruction. They contain no private or secret data.</label>
     <label v-if="session.fallback" class="check-field"><input v-model="allow_fallback" type="checkbox"/> Allow fallback through {{ session.fallback }}</label>
    </div>
    <template v-if="preview">
     <div v-if="scope==='all_versions' && session.parameters" class="actions" role="group" aria-label="Preview parameters">
      <label v-for="(parameter, name) in session.parameters" :key="name">
       Preview {{ name }}
       <select :value="review_arguments[name]" :disabled="!!busy || !!saved" @change="change_preview_parameter(name, $event)">
        <option v-for="value in parameter.values" :key="value" :value="value">{{ value }}</option>
       </select>
      </label>
     </div>
     <div class="actions" role="group" aria-label="Compare screen versions">
      <button type="button" :aria-pressed="view==='original'" @click="view='original'">Original</button>
      <button type="button" :aria-pressed="view==='preview'" @click="view='preview'">Preview</button>
     </div>
     <div ref="stage" class="review-stage" :style="{height: scaled_height + 'px'}">
      <div ref="surface" class="runtime-scene" :style="{transform: 'scale(' + scale + ')'}" inert/>
     </div>
     <details v-if="source_diff">
      <summary>YAML changes</summary>
      <pre tabindex="0" aria-label="YAML changes, minus for removals and plus for additions"><code><span v-for="(line, index) in source_diff" :key="index" :class="line.kind">{{ diff_prefix[line.kind] }} {{ line.text }}</span></code></pre>
     </details>
    </template>
   </template>
   <p v-else role="status">Screen edit saved.</p>
   <p v-if="error" class="notice error" role="alert">{{ error }}</p>
   <p v-else-if="busy" role="status">{{ busy==='generate' ? 'Generating and checking the preview…' : 'Saving the screen…' }}</p>
   <p v-else-if="preview && !has_changes && !saved" role="status">The preview contains no changes to save.</p>
  </div>
  <footer class="editor-actions actions">
   <template v-if="saved">
    <button type="button" :disabled="!!busy" @click="undo">Undo screen edit</button>
    <button type="button" :disabled="!!busy" @click="discard">Done</button>
   </template>
   <template v-else>
    <button v-if="busy==='generate'" type="button" @click="cancel_generation">Cancel generation</button>
    <button v-else type="button" :disabled="!!busy || !share || !draft.trim()" @click="generate(false)">{{ preview ? 'Refine' : 'Generate preview' }}</button>
    <button v-if="submitted" type="button" :disabled="!!busy || !share" @click="generate(true)">Try again</button>
    <button v-if="preview" type="button" class="apply" :disabled="!!busy || !has_changes" @click="apply">Apply changes</button>
    <button type="button" :disabled="busy==='save'" @click="discard">Discard</button>
   </template>
  </footer>
 </dialog>
</template>

<script setup lang="ts">
import { computed, onBeforeUnmount, ref, shallowRef, watch } from 'vue';
import { IconX } from '@tabler/icons-vue';
import { use_shell } from '../stores/shell';
import type { RenderFrame } from '@smoothie-control/contracts';
import type { ScreenAiEditScope } from '@smoothie-control/core';
import type { WebScreenAiSession } from '../screen_ai_editor';
import { screen_ai_source_diff } from '../screen_ai_source_diff';

const props = defineProps<{ session: WebScreenAiSession }>();
const emit = defineEmits<{ closed: [] }>();
const parameterized = Object.keys(props.session.target.parameters).length > 0;
const parameter_label = Object.values(props.session.target.parameters).join(', ');
const scope = ref<ScreenAiEditScope>(parameterized ? 'current_version' : 'all_versions');
const dialog = ref<HTMLDialogElement>();
const stage = ref<HTMLElement>();
const surface = ref<HTMLElement>();
const draft = ref('');
const share = ref(false);
const allow_fallback = ref(false);
const submitted = ref(false);
const busy = ref<'generate' | 'save'>();
const error = ref('');
const preview = shallowRef<RenderFrame>();
const baseline = shallowRef<RenderFrame>();
const has_changes = ref(false);
const view = ref<'original' | 'preview'>('preview');
const saved = ref<string>();
const sources = shallowRef<{original: string; candidate: string}>();
const source_diff = computed(() => sources.value && screen_ai_source_diff(sources.value.original, sources.value.candidate));
const diff_prefix = {context: ' ', removed: '−', added: '+'};
const origin_arguments = Object.fromEntries(Object.entries(props.session.target.parameters)
 .filter((entry): entry is [string, string] => typeof entry[1] === 'string'));
const review_arguments = shallowRef(origin_arguments);
const width = ref(1);
const shown = computed(() => view.value === 'original' ? baseline.value ?? props.session.original_frame : preview.value);
const scale = computed(() => Math.min(1, width.value / Math.max(1, shown.value?.viewport.width ?? 1)));
const scaled_height = computed(() => (shown.value?.viewport.height ?? 1) * scale.value);
let sequence = 0;

watch(stage, (element, _previous, cleanup) => {
 if (!element) return;
 const observer = new ResizeObserver(() => { width.value = element.clientWidth; });
 observer.observe(element);
 width.value = element.clientWidth;
 cleanup(() => observer.disconnect());
}, {flush: 'post'});
watch([surface, shown], ([element, frame], _previous, cleanup) => {
 if (!element || !frame) return;
 const result = props.session.paint(element, frame);
 if (result.ok) cleanup(result.value);
 else error.value = result.error.message;
}, {flush: 'post'});
const shell = use_shell();
watch([dialog, () => shell.snapshot?.alarm_active], ([element, alarm]) => {
 if (!element) return;
 if (alarm) { if (element.open) element.close(); }
 else if (!element.open) element.showModal();
}, { immediate: true, flush: 'post' });
onBeforeUnmount(() => { sequence++; props.session.controller.close(); dialog.value?.close(); });

/** Select the baseline before generation begins. */
function change_scope(event: Event): void {
 const next = (event.target as HTMLSelectElement).value as ScreenAiEditScope;
 const result = props.session.controller.select_scope(next);
 if (result.ok) scope.value = next;
 else error.value = result.error.message;
}

/** Render a review-only tuple using both locally admitted packs. */
function change_preview_parameter(name: string, event: Event): void {
 const label = event.target as HTMLSelectElement;
 const arguments_ = {...review_arguments.value, [name]: label.value};
 const result = props.session.controller.review_variant(arguments_);
 if (!result.ok) {
  error.value = result.error.message;
  label.value = review_arguments.value[name] ?? '';
  return;
 }
 error.value = '';
 review_arguments.value = arguments_;
 preview.value = result.value.frame;
 baseline.value = result.value.baseline_frame;
}

/** Generate or retry without dropping a previous valid preview. */
async function generate(retry: boolean): Promise<void> {
 if (!share.value || busy.value) return;
 if (!retry && (!/[^\t\n\v\f\r ]/.test(draft.value) || new TextEncoder().encode(draft.value).length > 32 * 1024)) {
  error.value = 'Enter nonempty text of at most 32 KiB.';
  return;
 }
 submitted.value = true;
 const attempt = ++sequence;
 busy.value = 'generate';
 error.value = '';
 props.session.approve(allow_fallback.value);
 const result = await (retry ? props.session.controller.retry() : props.session.controller.generate(draft.value));
 if (sequence !== attempt) return;
 busy.value = undefined;
 if (!result.ok) { error.value = result.error.message; return; }
 preview.value = result.value;
 baseline.value = props.session.controller.review_baseline();
 if (scope.value === 'all_versions' && props.session.parameters) {
  const variant = props.session.controller.review_variant(review_arguments.value);
  if (variant.ok) {
   preview.value = variant.value.frame;
   baseline.value = variant.value.baseline_frame;
  } else {
   error.value = variant.error.message;
   review_arguments.value = origin_arguments;
  }
 }
 has_changes.value = props.session.controller.has_changes();
 view.value = 'preview';
 const reviewed = props.session.controller.review_sources();
 if (reviewed) {
  const decoder = new TextDecoder();
  sources.value = {original: decoder.decode(reviewed.original), candidate: decoder.decode(reviewed.candidate)};
 }
}

/** Cancel the current attempt and retain the prompt and last accepted preview. */
function cancel_generation(): void {
 sequence++;
 props.session.controller.cancel();
 busy.value = undefined;
}

/** Commit the admitted preview. */
async function apply(): Promise<void> {
 busy.value = 'save';
 error.value = '';
 const result = await props.session.controller.apply();
 busy.value = undefined;
 if (result.ok) saved.value = result.value;
 else error.value = result.error.message;
}

/** Undo the exact saved revision. */
async function undo(): Promise<void> {
 if (!saved.value) return;
 busy.value = 'save';
 const result = await props.session.undo(scope.value, saved.value);
 busy.value = undefined;
 if (result.ok) emit('closed');
 else error.value = result.error.message;
}

/** Dismiss the editor and release its session. */
function discard(): void {
 if (busy.value !== 'save') emit('closed');
}
</script>

<style scoped>
.ai-editor{width:min(720px,calc(100vw - 24px));max-width:none;padding:0;max-height:calc(100dvh - 24px);overflow:hidden}
.ai-editor[open]{display:flex;flex-direction:column}
.ai-editor>*{margin:0}
.editor-heading,.editor-actions{padding:14px 18px;background:var(--surface)}
.editor-heading{display:flex;align-items:center;justify-content:space-between;gap:12px;border-bottom:1px solid var(--border)}
.editor-body{display:grid;grid-template-columns:minmax(0,1fr);gap:14px;padding:16px 18px;overflow:auto;min-height:0}
.editor-actions{border-top:1px solid var(--border)}
.disclosure{display:grid;gap:8px;color:var(--muted);font-size:12px;overflow-wrap:anywhere}
textarea{resize:vertical;min-height:96px}
.review-stage{overflow:hidden;background:var(--field)}
.review-stage>div{transform-origin:top left;pointer-events:none}
pre{max-height:180px;overflow:auto;background:var(--field);padding:10px;font-size:12px}
code span{display:block;min-width:max-content}
code .removed{background:rgba(220,68,68,.2)}
code .added{background:rgba(48,168,95,.2)}
.apply{border-color:var(--accent)}
</style>
