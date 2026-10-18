import { describe, expect, it } from 'bun:test';
import type { InputEvent } from '@smoothie-control/contracts';
import { ControlsInput, button_for_key, event_for_button, type ControlButton } from '../input/control_scheme';

function harness(scheme: 'none' | 'encoder' | 'cross' | 'two_button') {
 const events: InputEvent[] = [];
 const held_log: string[] = [];
 let now = 100;
 const input = new ControlsInput({ emit: event => events.push(event), now_ms: () => now++, on_held_change: held => held_log.push([...held].sort().join('+')) });
 input.set_scheme(scheme);
 return { input, events, held_log };
}
const kinds = (events: readonly InputEvent[]): string[] => events.map(event => event.kind === 'focus_move' ? `focus_move:${event.direction}` : `${event.kind}/${event.source}`);

describe('control scheme key mapping', () => {
 it('should map arrows to four directions in the cross scheme', () => {
  expect(['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].map(key => button_for_key('cross', key))).toEqual(['up', 'down', 'left', 'right']);
 });
 it('should rotate the encoder with up and down arrows and ignore left and right', () => {
  expect(button_for_key('encoder', 'ArrowUp')).toBe('ccw');
  expect(button_for_key('encoder', 'ArrowDown')).toBe('cw');
  expect(button_for_key('encoder', 'ArrowLeft')).toBeUndefined();
  expect(button_for_key('encoder', 'ArrowRight')).toBeUndefined();
 });
 it('should treat any arrow as Next in the two button scheme', () => {
  for (const key of ['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight']) expect(button_for_key('two_button', key)).toBe('next');
 });
 it('should map Space and Enter to click and Backspace and Escape to back in every active scheme', () => {
  for (const scheme of ['encoder', 'cross', 'two_button'] as const) {
   expect([' ', 'Enter', 'Backspace', 'Escape'].map(key => button_for_key(scheme, key))).toEqual(['click', 'click', 'back', 'back']);
  }
 });
 it('should not claim any key when the scheme is none or the key is unrelated', () => {
  expect(button_for_key('none', 'ArrowUp')).toBeUndefined();
  expect(button_for_key('none', ' ')).toBeUndefined();
  expect(button_for_key('cross', 'a')).toBeUndefined();
  expect(button_for_key('cross', 'Tab')).toBeUndefined();
 });
});

describe('control scheme events', () => {
 it('should produce encoder rotation with the encoder source', () => {
  expect(event_for_button('encoder', 'cw', 'keyboard', 5)).toEqual({ kind: 'focus_next', source: 'encoder', timestamp: 5, repeat: false });
  expect(event_for_button('encoder', 'ccw', 'pointer', 6)).toEqual({ kind: 'focus_previous', source: 'encoder', timestamp: 6, repeat: false });
 });
 it('should produce focus_move for cross directions only in cross', () => {
  expect(event_for_button('cross', 'left', 'pointer', 1)).toEqual({ kind: 'focus_move', direction: 'left', source: 'button', timestamp: 1, repeat: false });
  expect(event_for_button('encoder', 'left', 'pointer', 1)).toBeUndefined();
 });
 it('should tag click and back with the keyboard or button source', () => {
  expect(event_for_button('cross', 'click', 'keyboard', 1)?.source).toBe('keyboard');
  expect(event_for_button('cross', 'back', 'pointer', 1)?.source).toBe('button');
 });
});

describe('cross and encoder firing', () => {
 it('should fire on press, repeat navigation while held and not repeat click', () => {
  const { input, events } = harness('cross');
  input.press('down', 'ArrowDown', 'keyboard');
  input.press('down', 'ArrowDown', 'keyboard', true);
  input.release('down', 'ArrowDown');
  input.press('click', 'Enter', 'keyboard');
  input.press('click', 'Enter', 'keyboard', true);
  input.release('click', 'Enter');
  expect(kinds(events)).toEqual(['focus_move:down', 'focus_move:down', 'activate/keyboard']);
  expect(events[1]?.repeat).toBe(true);
 });
 it('should light a button while any source holds it and report changes once', () => {
  const { input, held_log } = harness('encoder');
  input.press('cw', 'ArrowDown', 'keyboard');
  input.press('cw', 'pointer:1', 'pointer');
  input.release('cw', 'ArrowDown');
  expect([...input.held()]).toEqual(['cw']);
  input.release('cw', 'pointer:1');
  expect(held_log).toEqual(['cw', '']);
 });
 it('should send momentary detents only in the encoder scheme', () => {
  const encoder = harness('encoder');
  encoder.input.detent('cw');
  encoder.input.detent('ccw');
  expect(kinds(encoder.events)).toEqual(['focus_next/encoder', 'focus_previous/encoder']);
  const cross = harness('cross');
  cross.input.detent('cw');
  expect(cross.events).toEqual([]);
 });
 it('should ignore everything while the scheme is none', () => {
  const { input, events, held_log } = harness('none');
  input.press('click', 'Enter', 'keyboard');
  input.release('click', 'Enter');
  expect(events).toEqual([]);
  expect(held_log).toEqual([]);
 });
});

describe('two button scheme', () => {
 it('should report the chord state to the highlight callback after the chord is recognised', () => {
  const log: string[] = [];
  const input = new ControlsInput({ emit: () => undefined, now_ms: () => 0, on_held_change: (held, chord) => log.push(`${[...held].sort().join('+')}|${chord}`) });
  input.set_scheme('two_button');
  input.press('next', 'a', 'pointer');
  input.press('click', 'b', 'pointer');
  input.release('next', 'a');
  input.release('click', 'b');
  expect(log).toEqual(['next|false', 'click+next|true', 'click|true', '|false']);
 });
 it('should fire Next and Click singly on release', () => {
  const { input, events } = harness('two_button');
  input.press('next', 'ArrowRight', 'keyboard');
  expect(events).toEqual([]);
  input.release('next', 'ArrowRight');
  input.press('click', 'Space', 'keyboard');
  expect(events.length).toBe(1);
  input.release('click', 'Space');
  expect(kinds(events)).toEqual(['focus_next/button', 'activate/keyboard']);
 });
 it('should send one back and no single events when Next then Click are held together', () => {
  const { input, events } = harness('two_button');
  input.press('next', 'ArrowDown', 'keyboard');
  input.press('click', 'pointer:2', 'pointer');
  expect(kinds(events)).toEqual(['back/button']);
  input.release('next', 'ArrowDown');
  input.release('click', 'pointer:2');
  expect(kinds(events)).toEqual(['back/button']);
  expect(input.is_chord_active()).toBe(false);
 });
 it('should send back for Click then Next in either release order', () => {
  const { input, events } = harness('two_button');
  input.press('click', 'Space', 'keyboard');
  input.press('next', 'ArrowUp', 'keyboard');
  input.release('next', 'ArrowUp');
  input.release('click', 'Space');
  expect(kinds(events)).toEqual(['back/keyboard']);
 });
 it('should stay silent when one chord button is pressed again while the other is still held', () => {
  const { input, events } = harness('two_button');
  input.press('next', 'a', 'pointer');
  input.press('click', 'b', 'pointer');
  input.release('click', 'b');
  input.press('click', 'b', 'pointer');
  expect(input.is_chord_active()).toBe(true);
  input.release('click', 'b');
  input.release('next', 'a');
  expect(kinds(events)).toEqual(['back/button']);
  input.press('next', 'a', 'pointer');
  input.release('next', 'a');
  expect(kinds(events)).toEqual(['back/button', 'focus_next/button']);
 });
 it('should ignore keyboard auto-repeat of a held button and send it once on release', () => {
  const { input, events } = harness('two_button');
  input.press('next', 'ArrowRight', 'keyboard');
  input.press('next', 'ArrowRight', 'keyboard', true);
  input.press('next', 'ArrowRight', 'keyboard', true);
  input.release('next', 'ArrowRight');
  expect(kinds(events)).toEqual(['focus_next/button']);
 });
 it('should treat several arrow keys as one Next button', () => {
  const { input, events } = harness('two_button');
  input.press('next', 'ArrowUp', 'keyboard');
  input.press('next', 'ArrowDown', 'keyboard');
  input.release('next', 'ArrowUp');
  expect(events).toEqual([]);
  input.release('next', 'ArrowDown');
  expect(kinds(events)).toEqual(['focus_next/button']);
 });
 it('should drop a half pressed chord silently on release_all and on scheme change', () => {
  const { input, events } = harness('two_button');
  input.press('next', 'ArrowUp', 'keyboard');
  input.release_all();
  input.release('next', 'ArrowUp');
  input.press('click', 'Space', 'keyboard');
  input.set_scheme('cross');
  input.release('click', 'Space');
  expect(events).toEqual([]);
  expect(input.held().size).toBe(0);
 });
 it('should fire Escape as back immediately without a Back key', () => {
  const { input, events } = harness('two_button');
  const button: ControlButton | undefined = button_for_key('two_button', 'Escape');
  expect(button).toBe('back');
  input.press('back', 'Escape', 'keyboard');
  expect(kinds(events)).toEqual(['back/keyboard']);
 });
});
