import { afterEach, describe, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import type { RenderNode } from '@smoothie-control/contracts';
import { apply_accessibility } from '../render/accessibility_bridge';
import { NodeReconciler } from '../render/node_reconciler';

const cleanups: (() => void | Promise<void>)[] = [];
afterEach(async () => { for (const cleanup of cleanups.splice(0).reverse()) await cleanup(); });
function document_of(): Document {
 const window = new Window({ url: 'https://browser-test.invalid' });
 cleanups.push(async () => { await window.happyDOM.close(); });
 return window.document as unknown as Document;
}
function node(id: string, kind: RenderNode['kind'], extra: Partial<RenderNode> = {}): RenderNode {
 const rect = { x: 0, y: 0, width: 100, height: 40 };
 return { id, kind, bounds: rect, clip: rect, style: {}, interaction: { enabled: true, focused: false, pressed: false, busy: false, unknown: false }, a11y: { label: id }, ...extra };
}
const focused = (item: RenderNode): RenderNode => ({ ...item, interaction: { ...item.interaction, focused: true } });

describe('accessibility roles from the core scene', () => {
 it('should apply an authored role and never override it with a kind-derived one', () => {
  const element = document_of().createElement('div');
  apply_accessibility(element, node('c', 'container', { a11y: { label: 'Status', role: 'status' } }));
  expect(element.getAttribute('role')).toBe('status');
  apply_accessibility(element, node('t', 'toggle', { value: true, a11y: { label: 'Custom', role: 'checkbox' } }));
  expect(element.getAttribute('role')).toBe('checkbox');
  expect(element.getAttribute('aria-checked')).toBe('true');
  apply_accessibility(element, node('p', 'progress', { value: 3, a11y: { label: 'Level', role: 'meter' }, min: 0, max: 10 }));
  expect(element.getAttribute('role')).toBe('meter');
  expect(element.getAttribute('aria-valuenow')).toBe('3');
  expect(element.getAttribute('aria-valuemax')).toBe('10');
 });
 it('should keep the existing kind-derived roles when none is authored', () => {
  const document = document_of();
  const role = (item: RenderNode): string | null => { const element = document.createElement('div'); apply_accessibility(element, item); return element.getAttribute('role'); };
  expect(role(node('i', 'icon'))).toBe('img');
  expect(role(node('m', 'image'))).toBe('img');
  expect(role(node('t', 'toggle'))).toBe('switch');
  expect(role(node('p', 'progress'))).toBe('progressbar');
  expect(role(node('l', 'list'))).toBe('listbox');
  expect(role(node('x', 'container'))).toBeNull();
 });
 it('should present an inert svg as an image and interactive surfaces as groups', () => {
  const document = document_of();
  const inert = document.createElement('canvas'); apply_accessibility(inert, node('s', 'svg', { a11y: { label: 'Logo' } }));
  expect(inert.getAttribute('role')).toBe('img');
  expect(inert.getAttribute('aria-label')).toBe('Logo');
  const live = document.createElement('canvas'); apply_accessibility(live, node('s', 'svg', { interactive: true }));
  expect(live.getAttribute('role')).toBe('group');
  const board = document.createElement('canvas'); apply_accessibility(board, node('b', 'canvas'));
  expect(board.getAttribute('role')).toBe('group');
 });
 it('should drop role and state attributes that no longer apply when an element is reused', () => {
  const element = document_of().createElement('div');
  apply_accessibility(element, node('t', 'toggle', { value: true }));
  expect(element.getAttribute('aria-checked')).toBe('true');
  apply_accessibility(element, node('c', 'container'));
  expect(element.hasAttribute('role')).toBe(false);
  expect(element.hasAttribute('aria-checked')).toBe(false);
  expect(element.hasAttribute('aria-valuenow')).toBe(false);
 });
 it('should expose tab and option selection state and range values for slider roles', () => {
  const element = document_of().createElement('div');
  apply_accessibility(element, node('c', 'container', { value: true, a11y: { label: 'Tab', role: 'tab' } }));
  expect(element.getAttribute('aria-selected')).toBe('true');
  apply_accessibility(element, node('c', 'container', { value: 7, min: 0, max: 20, a11y: { label: 'Gain', role: 'slider' } }));
  expect(element.getAttribute('aria-valuenow')).toBe('7');
  expect(element.hasAttribute('aria-selected')).toBe(false);
 });
 it('should make only enabled, focused interactive surfaces reachable from the keyboard', () => {
  const document = document_of();
  const tab_index = (item: RenderNode): number => { const element = document.createElement('canvas'); apply_accessibility(element, item); return element.tabIndex; };
  expect(tab_index(focused(node('s', 'svg', { interactive: true })))).toBe(0);
  expect(tab_index(node('s', 'svg', { interactive: true }))).toBe(-1);
  expect(tab_index(focused(node('s', 'svg')))).toBe(-1);
  expect(tab_index(focused(node('b', 'canvas')))).toBe(0);
  const disabled = focused(node('b', 'canvas'));
  expect(tab_index({ ...disabled, interaction: { ...disabled.interaction, enabled: false } })).toBe(-1);
 });
 it('exposes an overflowing reading region as a named keyboard focus target', () => {
  const document = document_of();
  const element = document.createElement('div');
  const reading = focused(node('reading', 'container', {
   interactive: true,
   a11y: { label: 'Interface research references', role: 'region' },
  }));
  apply_accessibility(element, reading);
  expect(element.getAttribute('role')).toBe('region');
  expect(element.getAttribute('aria-label')).toBe('Interface research references');
  expect(element.dataset.focused).toBe('true');
  expect(element.tabIndex).toBe(0);
  apply_accessibility(element, { ...reading, interactive: false });
  expect(element.tabIndex).toBe(-1);
 });
 it('should reconcile svg nodes into canvas elements and replace the element when the kind changes', () => {
  const document = document_of();
  const surface = document.createElement('div'); document.body.append(surface);
  const reconciler = new NodeReconciler(document);
  reconciler.reconcile([node('a', 'svg')], surface);
  const first = reconciler.nodes.get('a')!.element;
  expect(first.tagName).toBe('CANVAS');
  reconciler.reconcile([node('a', 'canvas')], surface);
  expect(reconciler.nodes.get('a')!.element.tagName).toBe('CANVAS');
  reconciler.reconcile([node('a', 'container')], surface);
  expect(reconciler.nodes.get('a')!.element.tagName).toBe('DIV');
  reconciler.dispose();
 });
});
