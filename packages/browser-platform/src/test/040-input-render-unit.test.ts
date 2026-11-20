import { afterEach, describe, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import type { InputEvent as RuntimeInput, RenderNode } from '@smoothie-control/contracts';
import { bind_composition } from '../input/composition_adapter';
import { NodeReconciler } from '../render/node_reconciler';
import { apply_accessibility } from '../render/accessibility_bridge';

const cleanups: (() => void | Promise<void>)[] = [];
function environment() {
 const window = new Window({ url: 'https://browser-test.invalid' });
 const previous_input = Object.getOwnPropertyDescriptor(globalThis, 'HTMLInputElement');
 const previous_area = Object.getOwnPropertyDescriptor(globalThis, 'HTMLTextAreaElement');
 Object.defineProperty(globalThis, 'HTMLInputElement', { configurable: true, value: window.HTMLInputElement });
 Object.defineProperty(globalThis, 'HTMLTextAreaElement', { configurable: true, value: window.HTMLTextAreaElement });
 cleanups.push(async () => {
  for (const [name, descriptor] of [['HTMLInputElement', previous_input], ['HTMLTextAreaElement', previous_area]] as const) {
   if (descriptor) Object.defineProperty(globalThis, name, descriptor); else Reflect.deleteProperty(globalThis, name);
  }
  await window.happyDOM.close();
 });
 const surface = window.document.createElement('div'); window.document.body.append(surface);
 return { window, surface, document: window.document as unknown as Document };
}
function node(id: string, kind: RenderNode['kind']): RenderNode {
 const rect = { x: 0, y: 0, width: 100, height: 40 };
 return { id, kind, bounds: rect, clip: rect, style: {}, interaction: { enabled: true, focused: false, pressed: false, busy: false, unknown: false }, a11y: { label: id } };
}
afterEach(async () => { for (const cleanup of cleanups.splice(0).reverse()) await cleanup(); });

describe('input and DOM ownership', () => {
 it('should mask secret inputs and update their type when secrecy changes', () => {
  const { document, surface } = environment(); const reconciler = new NodeReconciler(document);
  const field = node('password', 'text_input');
  reconciler.reconcile([{ ...field, secret: true }], surface as unknown as HTMLElement);
  const input = reconciler.nodes.get('password')!.element as HTMLInputElement;
  expect(input.type).toBe('password');
  reconciler.reconcile([field], surface as unknown as HTMLElement);
  expect(input.type).toBe('text');
  reconciler.dispose();
 });
 it('should expose unknown progress without a numeric accessibility value', () => {
  const { document } = environment(); const element = document.createElement('div');
  const progress = node('progress', 'progress');
  apply_accessibility(element, { ...progress, value: 52, min: 0, max: 100, interaction: { ...progress.interaction, unknown: true } });
  expect(element.getAttribute('role')).toBe('progressbar');
  expect(element.hasAttribute('aria-valuenow')).toBe(false);
  expect(element.getAttribute('aria-description')).toContain('Value unknown');
  apply_accessibility(element, { ...progress, value: 52, min: 0, max: 100 });
  expect(element.getAttribute('aria-valuenow')).toBe('52');
 });
 it('should deliver one replacement edit for an IME commit and suppress its duplicate input event', () => {
  const { window, surface } = environment(); const input = window.document.createElement('input'); surface.append(input);
  const events: RuntimeInput[] = [];
  const unbind = bind_composition({ surface: surface as unknown as HTMLElement, now_ms: () => 1, max_text_bytes: 16, emit: event => { events.push(event); return { ok: true, value: undefined }; }, report: error => { throw new Error(error.code); } }); cleanups.push(unbind);
  input.dispatchEvent(new window.CompositionEvent('compositionstart', { bubbles: true })); input.value = '日本';
  input.dispatchEvent(new window.CompositionEvent('compositionend', { bubbles: true }));
  input.dispatchEvent(new window.Event('input', { bubbles: true }));
  expect(events.map(event => event.kind)).toEqual(['composition_start', 'composition_end']);
  expect(events[1]).toMatchObject({ text: '日本', edit_mode: 'replace' });
  input.value = '日本語'; input.dispatchEvent(new window.Event('input', { bubbles: true })); expect(events[2]).toMatchObject({ kind: 'text', text: '日本語' });
 });
 it('should bound the final IME edit when focus is lost and remove listeners on disposal', () => {
  const { window, surface } = environment(); const input = window.document.createElement('input'); surface.append(input);
  const events: RuntimeInput[] = []; const errors: string[] = [];
  const unbind = bind_composition({ surface: surface as unknown as HTMLElement, now_ms: () => 1, max_text_bytes: 4, emit: event => { events.push(event); return { ok: true, value: undefined }; }, report: error => errors.push(error.code) });
  input.dispatchEvent(new window.CompositionEvent('compositionstart', { bubbles: true })); input.value = '日本語'; window.dispatchEvent(new window.Event('blur'));
  expect(events.some(event => event.kind === 'composition_end' && event.text === '日本語')).toBe(false);
  expect(errors).toContain('text_limit'); unbind(); const before = events.length;
  input.value = 'ok'; input.dispatchEvent(new window.Event('input', { bubbles: true })); expect(events.length).toBe(before);
 });
 it('should retain focused node identity and retire every asset owner despite cleanup errors', () => {
  const { document, surface } = environment(); const errors: unknown[] = []; const reconciler = new NodeReconciler(document, error => errors.push(error));
  reconciler.reconcile([node('edit', 'text_input'), node('action', 'button')], surface as unknown as HTMLElement);
  const edit = reconciler.nodes.get('edit')!; edit.element.focus();
  reconciler.reconcile([node('edit', 'text_input'), node('action', 'button')], surface as unknown as HTMLElement);
  expect(reconciler.nodes.get('edit')?.element).toBe(edit.element); expect(document.activeElement).toBe(edit.element);
  let released = 0; edit.release_assets = () => { throw new Error('release failure'); }; edit.release_draw_assets = () => { released++; };
  reconciler.dispose(); expect(released).toBe(1); expect(errors).toHaveLength(1); expect(surface.children.length).toBe(0);
  reconciler.dispose(); expect(released).toBe(1);
 });
});
