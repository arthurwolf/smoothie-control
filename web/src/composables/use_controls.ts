// External
import { ref, computed, watch, onMounted, onBeforeUnmount, type Ref, type ComputedRef } from 'vue';
// Ours
import { ControlsInput, button_for_key, type ControlButton } from '@smoothie-control/browser-platform';
import type { ControlScheme } from '@smoothie-control/contracts';
import { use_shell } from '../stores/shell';

const SCHEME_STORAGE_KEY = 'smoothie-control.controls.scheme';
const COLLAPSED_STORAGE_KEY = 'smoothie-control.controls.collapsed';
const SCHEMES: readonly ControlScheme[] = ['none', 'encoder', 'cross', 'two_button'];
/** Encoder-like default: it keeps the previous up/down/Enter/Escape keyboard behaviour and adds key hints. */
const DEFAULT_SCHEME: ControlScheme = 'encoder';
/** How long a momentary action (dial detent) stays lit. */
const FLASH_MS = 140;
/** Degrees the on-screen dial turns per encoder detent. */
const DIAL_DETENT_DEGREES = 24;

/** Reads a stored string; storage may be blocked or empty (private window, cleared site data). */
function read_stored(key: string): string | undefined {
 try { return window.localStorage.getItem(key) ?? undefined; } catch { return undefined; }
}

/** Writes a stored string and ignores blocked storage: the card then simply forgets on reload. */
function write_stored(key: string, value: string): void {
 try { window.localStorage.setItem(key, value); } catch { /* storage unavailable */ }
}

/** True when a key press belongs to text entry or a dialog, so the card must not take it. */
function is_typing_target(target: EventTarget | null): boolean {
 if (!(target instanceof HTMLElement)) return false;
 if (target instanceof HTMLInputElement || target instanceof HTMLTextAreaElement || target instanceof HTMLSelectElement) return true;
 return target.isContentEditable || target.closest('dialog[open], [role="dialog"]') !== null;
}

/**
 * True for a shell button or link the user reached with Tab (`tab_navigated`, reset by any pointer press).
 * Space/Enter on it keep their native meaning. Not `:focus-visible`: browsers also report a button that was
 * focused by mouse as focus-visible once any key has been pressed, which would swallow Click for mouse users.
 */
function is_tab_focused_activator(target: EventTarget | null, tab_navigated: boolean): boolean {
 if (!tab_navigated || !(target instanceof HTMLElement) || target.closest('.runtime-scene')) return false;
 return target.matches('button, a[href], summary, [role="button"]');
}

/** Public surface of {@link use_controls}. */
export interface ControlsState {
 readonly scheme: Ref<ControlScheme>;
 readonly collapsed: Ref<boolean>;
 /** Buttons lit right now: held by pointer or keyboard, or a momentary detent flash. */
 readonly lit: ComputedRef<ReadonlySet<ControlButton>>;
 /** Lit while Next+Click are held together (or Escape is used as Back in the two button scheme). */
 readonly chord_lit: ComputedRef<boolean>;
 /** Visual angle of the encoder dial; every encoder event (dial, keys, keyboard) turns it one detent. */
 readonly dial_angle: Ref<number>;
 select_scheme(scheme: ControlScheme): void;
 toggle_collapsed(): void;
 pointer_down(button: ControlButton, event: PointerEvent): void;
 pointer_up(button: ControlButton, event: PointerEvent): void;
 chord_down(event: PointerEvent): void;
 chord_up(event: PointerEvent): void;
 detent(direction: 'cw' | 'ccw'): void;
 /** A press and release without a pointer (assistive technology click). */
 tap(button: ControlButton): void;
 /** Press and release Next and Click together (assistive technology click on the chord key). */
 tap_chord(): void;
}

/**
 * Simulated hardware controls for the panel preview (controls-and-indicators-v0.1 section 2).
 * Owns the persisted scheme, the global keyboard capture and the held/lit state; the engine event
 * mapping and the two button chord live in browser-platform's {@link ControlsInput}.
 */
export function use_controls(): ControlsState {
 const shell = use_shell();
 const stored_scheme = read_stored(SCHEME_STORAGE_KEY);
 const scheme = ref<ControlScheme>(SCHEMES.find(item => item === stored_scheme) ?? DEFAULT_SCHEME);
 const stored_collapsed = read_stored(COLLAPSED_STORAGE_KEY);
 const collapsed = ref(stored_collapsed === undefined ? window.matchMedia('(max-width: 600px)').matches : stored_collapsed === '1');
 const held = ref<ReadonlySet<ControlButton>>(new Set());
 const flashed = ref<ReadonlySet<ControlButton>>(new Set());
 const chord_active = ref(false);
 const dial_angle = ref(0);
 const flash_timers = new Set<ReturnType<typeof setTimeout>>();
 /** Keyboard keys this composable took on keydown, so their keyup is taken too and nothing leaks to the scene. */
 const taken_keys = new Map<string, ControlButton>();
 /** True after Tab was pressed and until the next pointer press: focus then came from the keyboard. */
 let tab_navigated = false;
 let gesture_timer:ReturnType<typeof setTimeout>|undefined;
 let preference_signature='';
 let disposed=false;
 function schedule_gesture_deadline():void{
  if(gesture_timer!==undefined)clearTimeout(gesture_timer);gesture_timer=undefined;
  const deadline=input.deadline();if(disposed||deadline===undefined)return;
  gesture_timer=setTimeout(()=>{gesture_timer=undefined;input.tick(Math.max(0,Math.floor(window.performance.now())));},Math.max(0,deadline-window.performance.now()));
 }


 const input = new ControlsInput({
  now_ms: () => Math.max(0, Math.floor(window.performance.now())),
  emit: event => {
   if (event.source === 'encoder' && event.kind === 'focus_next') dial_angle.value += DIAL_DETENT_DEGREES;
   if (event.source === 'encoder' && event.kind === 'focus_previous') dial_angle.value -= DIAL_DETENT_DEGREES;
   shell.application?.dispatch_input(event);
  },
  on_deadline_change:schedule_gesture_deadline,
  on_gesture:(_press,action)=>{if(action)shell.application?.dispatch_gesture(action);},
  on_held_change: (next_held, next_chord) => { held.value = next_held; chord_active.value = next_chord; },
 });
 input.set_scheme(scheme.value);

 const lit = computed<ReadonlySet<ControlButton>>(() => new Set([...held.value, ...flashed.value]));
 const chord_lit = computed(() => chord_active.value || held.value.has('back'));

 function reset_held(): void {
  taken_keys.clear();
  input.release_all();
 }

 function select_scheme(next: ControlScheme): void {
  if (next === scheme.value) return;
  scheme.value = next;
 }

 function toggle_collapsed(): void { collapsed.value = !collapsed.value; }

 function on_pointerdown(): void { tab_navigated = false; }

 function on_keydown(event: KeyboardEvent): void {
  // Native modal dialogs own keyboard interaction, including Escape and arrow keys.
  if (document.querySelector('dialog[open]')) return;
  // Settings diagnostics own their keys; the capture adapter must not operate the panel as well.
  if (event.target instanceof Element && event.target.closest('[data-panel-keyboard="local"]')) return;
  if (event.key === 'Tab') tab_navigated = true;
  if (event.isComposing || event.keyCode === 229 || event.ctrlKey || event.metaKey || event.altKey) return;
  const button = button_for_key(scheme.value, event.key);
  if (!button || is_typing_target(event.target)) return;
  if (button === 'click' && is_tab_focused_activator(event.target, tab_navigated)) return;
  // Capture phase + stopPropagation: the runtime surface keeps its legacy key adapter, which must not also act.
  event.preventDefault();
  event.stopPropagation();
  taken_keys.set(event.key, button);
  input.press(button, `key:${event.key}`, 'keyboard', event.repeat);
 }

 function on_keyup(event: KeyboardEvent): void {
  const button = taken_keys.get(event.key);
  if (!button) return;
  taken_keys.delete(event.key);
  event.preventDefault();
  event.stopPropagation();
  input.release(button, `key:${event.key}`);
 }

 function on_visibility_change(): void { if (document.hidden) reset_held(); }

 function pointer_down(button: ControlButton, event: PointerEvent): void {
  if (event.pointerType === 'mouse' && event.button !== 0) return;
  event.preventDefault();
  try { (event.currentTarget as HTMLElement).setPointerCapture(event.pointerId); } catch { /* pointer already gone */ }
  input.press(button, `pointer:${event.pointerId}`, 'pointer');
 }

 function pointer_up(button: ControlButton, event: PointerEvent): void { input.release(button, `pointer:${event.pointerId}`); }

 /** Mouse users cannot hold two keys at once, so this key holds Next and Click together (the Back chord). */
 function chord_down(event: PointerEvent): void {
  if (event.pointerType === 'mouse' && event.button !== 0) return;
  event.preventDefault();
  try { (event.currentTarget as HTMLElement).setPointerCapture(event.pointerId); } catch { /* pointer already gone */ }
  input.press('next', `chord:${event.pointerId}`, 'pointer');
  input.press('click', `chord:${event.pointerId}`, 'pointer');
 }

 function chord_up(event: PointerEvent): void {
  input.release('next', `chord:${event.pointerId}`);
  input.release('click', `chord:${event.pointerId}`);
 }

 function tap(button: ControlButton): void {
  input.press(button, 'tap', 'pointer');
  input.release(button, 'tap');
 }

 function tap_chord(): void {
  input.press('next', 'tap-chord', 'pointer');
  input.press('click', 'tap-chord', 'pointer');
  input.release('next', 'tap-chord');
  input.release('click', 'tap-chord');
 }

 function detent(direction: 'cw' | 'ccw'): void {
  input.detent(direction);
  flashed.value = new Set([...flashed.value, direction]);
  const timer = setTimeout(() => {
   flash_timers.delete(timer);
   const next = new Set(flashed.value);
   next.delete(direction);
   flashed.value = next;
  }, FLASH_MS);
  flash_timers.add(timer);
 }

 // Side effects only: persist, tell the engine, and drop held state that belonged to the old scheme.
 watch(scheme, value => {
  write_stored(SCHEME_STORAGE_KEY, value);
  reset_held();
  input.set_scheme(value);
  shell.application?.set_controls(value);
 });
 watch(collapsed, value => write_stored(COLLAPSED_STORAGE_KEY, value ? '1' : '0'));
 // Startup (and any later re-attach of the application): the engine starts with the default scheme.
 watch([()=>shell.application,scheme],([application,current_scheme])=>{
  preference_signature='';input.configure_gestures(undefined);application?.set_controls(current_scheme);
  if(application)void application.read_gesture_settings(current_scheme).then(result=>{
   if(!result.ok&&!disposed&&shell.application===application&&scheme.value===current_scheme)shell.error=result.error.message;
  }).catch(()=>{if(!disposed)shell.error='Unable to load button preferences.';});
 },{immediate:true});
 watch(()=>shell.snapshot?.gesture_preferences?.[scheme.value],value=>{
  const signature=JSON.stringify(value)??'';if(signature===preference_signature)return;
  preference_signature=signature;input.configure_gestures(value);
 },{immediate:true});
 // A pending click belongs to the screen where it began, never a newly loaded screen.
 watch(()=>`${shell.snapshot?.runtime.package_revision??''}:${shell.snapshot?.runtime.screen_instance_id??''}`,reset_held);


 onMounted(() => {
  window.addEventListener('keydown', on_keydown, { capture: true });
  window.addEventListener('keyup', on_keyup, { capture: true });
  window.addEventListener('pointerdown', on_pointerdown, { capture: true });
  window.addEventListener('blur', reset_held);
  document.addEventListener('visibilitychange', on_visibility_change);
 });
 onBeforeUnmount(() => {
  disposed=true;if(gesture_timer!==undefined)clearTimeout(gesture_timer);
  window.removeEventListener('keydown', on_keydown, { capture: true });
  window.removeEventListener('keyup', on_keyup, { capture: true });
  window.removeEventListener('pointerdown', on_pointerdown, { capture: true });
  window.removeEventListener('blur', reset_held);
  document.removeEventListener('visibilitychange', on_visibility_change);
  for (const timer of flash_timers) clearTimeout(timer);
  flash_timers.clear();
  reset_held();
 });

 return { scheme, collapsed, lit, chord_lit, dial_angle, select_scheme, toggle_collapsed, pointer_down, pointer_up, chord_down, chord_up, detent, tap, tap_chord };
}
