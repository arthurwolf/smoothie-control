import { is_system_priority_frame } from '../composition/alarm_frame';
import type { ControlScheme, InputEvent, RenderFrame, RenderNode, Result } from '@smoothie-control/contracts';
import {
 EntryModel, REVEAL_MS, default_entry_config, derive_entry_mode, entry_charset_from,
 type EntryBox, type EntryMode, type EntryOp, type EntryView,
} from './entry_model';

/**
 * Preview counterpart of the firmware entry screen (docs/wifi-setup/DESIGN.md section 1).
 *
 * Tapping a text field or activating an editable field with simulated controls opens this screen instead of the
 * browser's native input; every input event is consumed until Done or Cancel. Done emits focus, text(replace) and
 * activate, exactly the sequence the firmware stages, and Cancel emits nothing. All rectangles come from the shared
 * `EntryModel` layout; the DOM only paints them at absolute positions.
 *
 * Preview-only differences: scheme `none` keeps native keyboard activation, and mouse clicks on a key pick it directly in both
 * modes (the firmware needs a touch panel for that).
 */
export interface EntryScreenConfig {
 readonly now_ms: () => number;
 /** Receives the events the host should dispatch, bypassing this interceptor. */
 readonly emit: (event: InputEvent) => Result<void>;
 readonly controls: () => ControlScheme;
 /** True when a pointing device is present next to the control scheme (the preview always has a mouse). */
 readonly touch_present: boolean;
 readonly frame: () => RenderFrame | undefined;
 readonly set_timeout: (callback: () => void, delay_ms: number) => unknown;
 readonly clear_timeout: (handle: unknown) => void;
 readonly on_change: () => void;
}

const EDITABLE: ReadonlySet<string> = new Set(['text_input', 'number_input']);
const JOYSTICK_EDGE = 0.5;

export function is_entry_target(node: RenderNode | undefined): node is RenderNode {
 return node !== undefined && EDITABLE.has(node.kind) && node.interaction.enabled && node.clip.width > 0 && node.clip.height > 0;
}

export class EntryScreenController {
 private model: EntryModel | undefined;
 private node_id = '';
 private preedit = '';
 private reveal_handle: unknown;
 private stick: 'up' | 'down' | 'left' | 'right' | undefined;
 private stick_pressed = false;
 constructor(private readonly config: EntryScreenConfig) {}

 get is_open(): boolean { return this.model !== undefined; }
 get mode(): EntryMode | undefined { return this.model?.mode; }
 get draft(): string | undefined { return this.model?.draft; }
 get title(): string | undefined { return this.model?.config.title; }
 get description(): string | undefined { return this.config.frame()?.nodes.find(node => node.id === this.node_id)?.a11y.description; }

 /** Layout for the current state, or undefined while closed. */
 view(): EntryView | undefined {
  const frame = this.config.frame();
  if (!this.model || !frame || is_system_priority_frame(frame)) return undefined;
  const viewport = frame.viewport;
  return this.model.layout(viewport.width, viewport.height, viewport.shape === 'round', this.config.now_ms(), this.preedit);
 }

 /** Returns true when the event was consumed (the host must not forward it). */
 intercept(event: InputEvent): boolean {
  if (is_system_priority_frame(this.config.frame())) return false;
  if (this.model) return this.handle_open(event);
  return this.try_open(event);
 }

 /** A key was clicked in the overlay. */
 pick(cell: number): void {
  if (this.model) this.apply({ op: 'pick', index: this.model.pick_index_for_cell(cell) });
 }
 cancel(): void { if (this.model) this.apply({ op: 'back' }); }
 dispose(): void { this.close(); }

 private try_open(event: InputEvent): boolean {
  const scheme = this.config.controls();
  if (scheme === 'none' && event.kind !== 'pointer_up') return false;
  const frame = this.config.frame();
  if (!frame) return false;
  let target: RenderNode | undefined;
  let by_pointer = false;
  if (event.kind === 'activate') {
   target = frame.nodes.find(node => node.id === frame.focus_id);
  } else if (event.kind === 'pointer_up') {
   by_pointer = true;
   target = [...frame.nodes].reverse().find(node => is_entry_target(node)
    && event.x >= node.clip.x && event.x < node.clip.x + node.clip.width && event.y >= node.clip.y && event.y < node.clip.y + node.clip.height
    && event.x >= node.bounds.x && event.x < node.bounds.x + node.bounds.width && event.y >= node.bounds.y && event.y < node.bounds.y + node.bounds.height);
  }
  if (!is_entry_target(target) || (scheme === 'none' && target.kind === 'number_input')) return false;
  if (event.kind === 'pointer_up') {
   // The engine received the press. Release its capture without activating the
   // field, since this interceptor owns the editor for this gesture.
   this.config.emit({ ...event, kind: 'pointer_cancel', repeat: false });
  }
  const numeric = target.kind === 'number_input';
  const initial = target.text ?? (typeof target.value === 'string' || typeof target.value === 'number' ? String(target.value) : '');
  this.model = new EntryModel(default_entry_config({
   mode: derive_entry_mode(scheme, this.config.touch_present, by_pointer),
   charset: entry_charset_from(target.charset, numeric),
   secret: target.secret === true,
   max_length: Math.min(target.max_length ?? 256, 4096), // same default and cap as the firmware editor
   title: target.a11y.label,
   initial,
  }));
  this.node_id = target.id;
  this.preedit = '';
  this.stick = undefined;
  this.stick_pressed = false;
  this.config.on_change();
  return true;
 }

 private handle_open(event: InputEvent): boolean {
  const frame = this.config.frame();
  if (!frame || !frame.nodes.some(node => node.id === this.node_id)) {
   // The screen changed underneath the editor (navigation, package switch): drop it and let the event through.
   this.close();
   return false;
  }
  switch (event.kind) {
   case 'focus_move': this.apply({ op: event.direction }); break;
   case 'focus_next': this.apply({ op: 'next' }); break;
   case 'focus_previous': this.apply({ op: 'previous' }); break;
   case 'adjust': if (event.delta !== 0) this.apply({ op: event.delta > 0 ? 'next' : 'previous' }); break;
   case 'activate': this.apply({ op: 'select' }); break;
   case 'back': this.apply({ op: 'back' }); break;
   case 'text': this.preedit = ''; this.apply({ op: event.edit_mode === 'replace' ? 'replace' : 'text', text: event.text }); break;
   case 'composition_start': this.preedit = ''; this.config.on_change(); break;
   case 'composition_update': this.preedit = event.text; this.config.on_change(); break;
   case 'composition_end': this.preedit = ''; if (event.text) this.apply({ op: event.edit_mode === 'replace' ? 'replace' : 'text', text: event.text }); else this.config.on_change(); break;
   case 'key': if (event.pressed) this.handle_key(event.key, event.modifiers); break;
   case 'joystick': this.handle_joystick(event.x, event.y, event.pressed); break;
   default: break;
  }
  return true;
 }

 handle_key(key: string, modifiers: readonly string[]): void {
  if (key === 'Backspace') this.apply({ op: 'backspace' });
  else if (key === 'Enter') this.apply({ op: 'done' });
  else if (key === 'Escape') this.apply({ op: 'back' });
  else if (key === 'Tab') this.apply({ op: modifiers.includes('Shift') ? 'previous' : 'next' });
  else if (key === 'ArrowUp') this.apply({ op: 'up' });
  else if (key === 'ArrowDown') this.apply({ op: 'down' });
  else if (key === 'ArrowLeft') this.apply({ op: 'left' });
  else if (key === 'ArrowRight') this.apply({ op: 'right' });
  else if (Array.from(key).length === 1 && !modifiers.includes('Control') && !modifiers.includes('Meta') && !modifiers.includes('Alt')) this.apply({ op: 'text', text: key });
 }

 /** Edge-triggered like the firmware: one step per push beyond the threshold along the dominant axis, press = select. */
 private handle_joystick(x: number, y: number, pressed: boolean): void {
  const magnitude = Math.max(Math.abs(x), Math.abs(y));
  const direction = magnitude < JOYSTICK_EDGE ? undefined : Math.abs(x) >= Math.abs(y) ? (x < 0 ? 'left' : 'right') : (y < 0 ? 'up' : 'down');
  const moved = direction !== undefined && direction !== this.stick;
  this.stick = direction;
  const pressed_edge = pressed && !this.stick_pressed;
  this.stick_pressed = pressed;
  if (moved && direction) this.apply({ op: direction });
  else if (pressed_edge) this.apply({ op: 'select' });
 }

 private apply(step: { op: EntryOp; text?: string; index?: number }): void {
  const model = this.model;
  if (!model) return;
  const viewport = this.config.frame()?.viewport;
  if (viewport) model.set_viewport({ width: viewport.width, height: viewport.height, round: viewport.shape === 'round' });
  model.apply({ ...step, now_ms: this.config.now_ms() });
  if (model.outcome === 'editing') {
   this.arm_reveal();
   this.config.on_change();
   return;
  }
  const committed = model.outcome === 'committed';
  const draft = model.draft;
  const node_id = this.node_id;
  this.close();
  if (committed) this.commit(node_id, draft);
  this.config.on_change();
 }

 private commit(node_id: string, draft: string): void {
  const base = { source: 'keyboard' as const, timestamp: this.config.now_ms(), repeat: false };
  this.config.emit({ ...base, kind: 'focus', node_id });
  this.config.emit({ ...base, kind: 'text', text: draft, edit_mode: 'replace' });
  this.config.emit({ ...base, kind: 'activate' });
 }

 private arm_reveal(): void {
  this.disarm_reveal();
  if (!this.model?.config.secret) return;
  this.reveal_handle = this.config.set_timeout(() => { this.reveal_handle = undefined; this.config.on_change(); }, REVEAL_MS + 20);
 }

 private disarm_reveal(): void {
  if (this.reveal_handle !== undefined) this.config.clear_timeout(this.reveal_handle);
  this.reveal_handle = undefined;
 }

 private close(): void {
  this.disarm_reveal();
  this.model = undefined;
  this.node_id = '';
  this.preedit = '';
 }
}

/** Compare model rectangles without forcing a browser layout read. */
function same_box(a: EntryBox, b: EntryBox): boolean {
 return a.x === b.x && a.y === b.y && a.w === b.w && a.h === b.h;
}

/** Reuse the keyboard only if every painted property except draft and counter matches. */
function same_keyboard(a: EntryView, b: EntryView): boolean {
 return a.mode === b.mode && a.level === b.level && a.title === b.title && a.hint === b.hint &&
  Boolean(a.counter) === Boolean(b.counter) && same_box(a.title_box, b.title_box) &&
  same_box(a.draft_box, b.draft_box) && same_box(a.counter_box, b.counter_box) && same_box(a.hint_box, b.hint_box) &&
  a.cells.length === b.cells.length && a.cells.every((cell, index) => {
   const next = b.cells[index]!;
   return cell.label === next.label && cell.kind === next.kind && cell.selected === next.selected && cell.active === next.active && same_box(cell.box, next.box);
  });
}

/** Paints the controller's layout into `host` with absolutely positioned boxes (no CSS flex or grid). */
export class EntryOverlay {
 private readonly root: HTMLElement;
 private painted?: { view: EntryView; viewport: string; draft: HTMLElement; counter?: HTMLElement };
 constructor(private readonly host: HTMLElement, private readonly controller: Pick<EntryScreenController, 'view' | 'title' | 'description' | 'pick'> & Partial<Pick<EntryScreenController, 'handle_key'>>, private readonly frame: () => Pick<RenderFrame, 'viewport'> | undefined) {
  const document = host.ownerDocument;
  this.root = document.createElement('div');
  this.root.className = 'entry-screen';
  this.root.hidden = true;
  Object.assign(this.root.style, { position: 'absolute', left: '0', top: '0', zIndex: '20', overflow: 'hidden', boxSizing: 'border-box', fontFamily: 'inherit', background: 'var(--surface, #12151c)', color: 'var(--foreground, #e6e9f0)' });
  this.root.tabIndex = -1;
  this.root.addEventListener('keydown', event => {
   if (!controller.handle_key || event.altKey || event.ctrlKey || event.metaKey || event.isComposing) return;
   event.stopPropagation();
   event.preventDefault();
   controller.handle_key(event.key, event.shiftKey ? ['Shift'] : []);
  });
  this.root.setAttribute('role', 'dialog');
  this.root.setAttribute('aria-modal', 'true');
  host.append(this.root);
 }

 dispose(): void { this.painted = undefined; this.root.remove(); }

 render(): void {
  const view = this.controller.view();
  const frame = this.frame();
  if (!view || !frame) { this.painted = undefined; this.root.hidden = true; this.root.replaceChildren(); return; }
  const document = this.host.ownerDocument;
  const { width, height, shape } = frame.viewport;
  const viewport = `${width}:${height}:${shape}`;
  const label = this.controller.title || view.title;
  const description = this.controller.description;
  if (this.root.getAttribute('aria-label') !== label) this.root.setAttribute('aria-label', label);
  if (this.root.getAttribute('aria-description') !== (description || null)) {
   if (description) this.root.setAttribute('aria-description', description);
   else this.root.removeAttribute('aria-description');
  }
  const previous = this.painted;
  if (previous && previous.viewport === viewport && same_keyboard(previous.view, view)) {
   if (previous.view.draft !== view.draft) previous.draft.textContent = view.draft;
   if (previous.counter && previous.view.counter !== view.counter) previous.counter.textContent = view.counter;
   previous.view = view;
   return;
  }
  const take_focus = this.root.hidden || this.root.contains(document.activeElement);
  this.root.hidden = false;
  this.root.dataset.mode = view.mode;
  Object.assign(this.root.style, { width: `${width}px`, height: `${height}px`, borderRadius: shape === 'round' ? '50%' : '0' });
  const place = (el: HTMLElement, box: { x: number; y: number; w: number; h: number }): void => {
   Object.assign(el.style, { position: 'absolute', left: `${box.x}px`, top: `${box.y}px`, width: `${box.w}px`, height: `${box.h}px`, boxSizing: 'border-box', overflow: 'hidden', whiteSpace: 'nowrap', textOverflow: 'ellipsis', textAlign: 'center', display: 'block' });
  };
  const text_box = (cls: string, text: string, box: { x: number; y: number; w: number; h: number }, extra: Partial<CSSStyleDeclaration> = {}): HTMLElement => {
   const el = document.createElement('div');
   el.className = cls;
   el.textContent = text;
   place(el, box);
   el.style.lineHeight = `${Math.max(1, box.h)}px`;
   Object.assign(el.style, extra);
   return el;
  };
  const children: HTMLElement[] = [
   text_box('entry-title', view.title, view.title_box, { fontWeight: '600', fontSize: shape === 'round' && Math.min(width, height) >= 160 && Math.min(width, height) < 230 ? '12px' : '13px' }),
   text_box('entry-draft', view.draft, view.draft_box, { border: '1px solid var(--border, #39404f)', borderRadius: '6px', fontFamily: 'monospace', fontSize: view.draft_box.h <= 16 ? '12px' : '14px', lineHeight: `${Math.max(1, view.draft_box.h - 2)}px`, background: 'var(--field, #0d1016)' }),
  ];
  if (view.counter) children.push(text_box('entry-counter', view.counter, view.counter_box, { fontSize: '11px', opacity: '0.7' }));
  children.push(text_box('entry-hint', view.hint, view.hint_box, { fontSize: '11px', opacity: '0.7' }));
  view.cells.forEach((cell, index) => {
   const key = document.createElement('button');
   key.type = 'button';
   key.className = 'entry-key';
   key.tabIndex = -1;
   key.textContent = cell.label;
   key.dataset.kind = cell.kind;
   key.dataset.selected = String(cell.selected);
   if (cell.kind === 'page' || cell.kind === 'shift') key.setAttribute('aria-pressed',String(cell.active));
   const font = Math.max(8,Math.min(cell.kind==='character'?24:16,Math.floor(cell.box.h*.58),Math.floor((cell.box.w-2)/(Math.max(1,cell.label.length)*.64))));
   key.setAttribute('aria-label', cell.kind === 'cursor_left' ? 'Cursor left' : cell.kind === 'cursor_right' ? 'Cursor right' : cell.label);
   place(key, cell.box);
   Object.assign(key.style, {
    minHeight: '0', minWidth: '0', padding: '0', fontSize: font+'px', touchAction: 'manipulation', cursor: 'pointer', borderRadius: '5px', border: '1px solid var(--border, #39404f)',
    outline: cell.selected ? '2px solid var(--accent, #6ea8fe)' : 'none', outlineOffset: '-2px',
    background: cell.active ? 'var(--accent, #6ea8fe)' : 'var(--raised, #1c212b)', color: cell.active ? 'var(--on-accent, #0b0e14)' : 'inherit',
   });
   // A touch release can open the overlay before Chromium dispatches the
   // synthetic click. Only accept pointer clicks that began on this key.
   let pressed = false;
   key.addEventListener('pointerdown', () => { pressed = true; });
   key.addEventListener('pointercancel', () => { pressed = false; });
   key.addEventListener('click', event => {
    event.preventDefault();
    event.stopPropagation();
    const activate = pressed || event.detail === 0;
    pressed = false;
    if (activate) this.controller.pick(index);
   });
   children.push(key);
  });
  this.root.replaceChildren(...children);
  if (take_focus && this.controller.handle_key) this.root.focus({ preventScroll: true });
  this.painted = { view, viewport, draft: children[1]!, counter: view.counter ? children[2] : undefined };
 }
}
