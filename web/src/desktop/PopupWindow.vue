<template>
 <div v-if="keep" hidden><Teleport :to="root ?? 'body'" :disabled="!root"><slot/></Teleport></div>
 <Teleport v-else-if="root" :to="root"><slot/></Teleport>
</template>
<script setup lang="ts">
// A native pop-up window whose content is rendered by this window's Vue app (Teleport), so every
// component keeps using the one application instance, store and machine connection.
import { onBeforeUnmount, onMounted, shallowRef, watch } from 'vue';

const props = defineProps<{ name: string; title: string; open: boolean; keep?: boolean; forwardKeys?: boolean }>();
const emit = defineEmits<{ closed: [] }>();
const root = shallowRef<HTMLElement>();
let child: Window | null = null;
let poll: ReturnType<typeof setInterval> | undefined;
let observer: MutationObserver | undefined;
let setup_timer: ReturnType<typeof setInterval> | undefined;
let detach_keys: (() => void) | undefined;

const ROOT_ID = 'desk-popup-root';

/** Create (or recreate) the host element, copy the page styles and mirror the theme into the pop-up document. */
function prepare(target: Window): void {
 const doc = target.document;
 if (doc.getElementById(ROOT_ID)) return;
 doc.title = props.title;
 doc.documentElement.lang = 'en';
 if (!doc.querySelector('meta[charset]')) { const charset = doc.createElement('meta'); charset.setAttribute('charset', 'utf-8'); doc.head.prepend(charset); }
 for (const node of document.head.querySelectorAll('link[rel="stylesheet"], style')) doc.head.appendChild(node.cloneNode(true));
 const sync = (): void => { doc.documentElement.dataset.theme = document.documentElement.dataset.theme ?? 'material-dark'; };
 sync();
 observer?.disconnect();
 observer = new MutationObserver(sync);
 observer.observe(document.documentElement, { attributes: true, attributeFilter: ['data-theme'] });
 doc.body.className = 'desk-popup-body';
 const host = doc.createElement('div');
 host.id = ROOT_ID;
 host.className = 'desk-popup';
 doc.body.replaceChildren(host);
 root.value = host;
}

function forward_keys(target: Window): () => void {
 const relay = (event: KeyboardEvent): void => {
  const origin = event.target as Element | null;
  if (origin && /^(INPUT|TEXTAREA|SELECT)$/.test(origin.tagName)) return;
  const copy = new KeyboardEvent(event.type, { key: event.key, code: event.code, repeat: event.repeat, shiftKey: event.shiftKey, ctrlKey: event.ctrlKey, altKey: event.altKey, metaKey: event.metaKey, bubbles: true, cancelable: true });
  document.body.dispatchEvent(copy);
  if (copy.defaultPrevented) event.preventDefault();
 };
 target.addEventListener('keydown', relay, true);
 target.addEventListener('keyup', relay, true);
 return () => { target.removeEventListener('keydown', relay, true); target.removeEventListener('keyup', relay, true); };
}

function attach(): void {
 if (child && !child.closed) { child.focus(); return; }
 const target = window.open('about:blank', props.name, 'popup=yes');
 if (!target) { emit('closed'); return; }
 child = target;
 prepare(target);
 // Electron may commit its own about:blank navigation after open(); re-prepare for a moment if the host vanished.
 let tries = 0;
 setup_timer = setInterval(() => { if (!child || child.closed || ++tries > 20) { clearInterval(setup_timer); return; } prepare(child); }, 100);
 if (props.forwardKeys) detach_keys = forward_keys(target);
 poll = setInterval(() => { if (child?.closed) release(true); }, 400);
 target.focus();
}

function release(notify: boolean): void {
 if (poll) clearInterval(poll);
 if (setup_timer) clearInterval(setup_timer);
 poll = undefined; setup_timer = undefined;
 observer?.disconnect(); observer = undefined;
 detach_keys?.(); detach_keys = undefined;
 root.value = undefined;
 const target = child; child = null;
 if (target && !target.closed) target.close();
 if (notify) emit('closed');
}

watch(() => props.open, open => { if (open) attach(); else release(false); });
watch(() => props.title, title => { if (child && !child.closed) child.document.title = title; });
onMounted(() => { if (props.open) attach(); window.addEventListener('beforeunload', close_all); });
function close_all(): void { release(false); }
onBeforeUnmount(() => { window.removeEventListener('beforeunload', close_all); release(false); });
</script>
