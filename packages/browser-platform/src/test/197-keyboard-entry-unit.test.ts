import { afterEach, describe, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import type { InputEvent } from '@smoothie-control/contracts';
import { bind_modality } from '../input/modality_adapter';

const cleanups: (() => void | Promise<void>)[] = [];
afterEach(async () => { for (const cleanup of cleanups.splice(0).reverse()) await cleanup(); });

function panel(focused = false) {
 const window = new Window({ url: 'https://browser-test.invalid' });
 cleanups.push(async () => { await window.happyDOM.close(); });
 // The adapter checks related targets against the page's own Node class.
 const previous = globalThis.Node;
 globalThis.Node = window.Node as unknown as typeof Node;
 cleanups.push(() => { globalThis.Node = previous; });
 const document = window.document as unknown as Document;
 const surface = document.createElement('div');
 document.body.append(surface);
 const sent: InputEvent[] = [];
 cleanups.push(bind_modality({
  surface, has_focus: () => focused, now_ms: () => 5,
  emit: event => { sent.push(event); return { ok: true, value: undefined }; }
 }));
 const press = (key: string) => document.dispatchEvent(new window.KeyboardEvent('keydown', { key, bubbles: true }) as unknown as Event);
 const enter = () => surface.dispatchEvent(new window.FocusEvent('focusin', { bubbles: true }) as unknown as Event);
 const point = () => document.dispatchEvent(new window.Event('pointerdown', { bubbles: true }) as unknown as Event);
 return { surface, sent, press, enter, point };
}

describe('entering the panel from the keyboard', () => {
 it('should select the first control when Tab brings the focus in', () => {
  const { surface, sent, press, enter } = panel();
  press('Tab');
  enter();
  expect(sent.map(event => event.kind)).toEqual(['focus_next']);
  expect(surface.dataset.modality).toBe('keys');
 });
 it('should keep the control that already owns the focus', () => {
  const { sent, press, enter } = panel(true);
  press('Tab');
  enter();
  expect(sent).toEqual([]);
 });
 it('should not select anything after a tap, nor when a script restores the focus', () => {
  const { surface, sent, press, enter, point } = panel();
  enter();
  press('Tab');
  point();
  enter();
  expect(sent).toEqual([]);
  expect(surface.dataset.modality).toBe('pointer');
 });
});
