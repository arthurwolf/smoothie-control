import { describe, expect, it } from 'bun:test';
import type { InputEvent } from '@smoothie-control/contracts';
import { GamepadAdapter } from '../input/gamepad_adapter';

/** Fake window with manual animation frames and gamepad connection events. */
function environment() {
 const listeners = new Map<string, Set<() => void>>();
 const frames = new Map<number, () => void>();
 let next = 1; let frame_requests = 0;
 const state = { pads: [] as ({ connected: boolean; axes: number[]; buttons: { pressed: boolean }[] } | null)[], now: 0, focused: true };
 const window = {
  addEventListener: (type: string, listener: () => void) => { (listeners.get(type) ?? listeners.set(type, new Set()).get(type)!).add(listener); },
  removeEventListener: (type: string, listener: () => void) => { listeners.get(type)?.delete(listener); },
  requestAnimationFrame: (callback: () => void) => { const id = next++; frame_requests++; frames.set(id, callback); return id; },
  cancelAnimationFrame: (id: number) => { frames.delete(id); },
 } as unknown as Window;
 const events: InputEvent[] = [];
 const adapter = new GamepadAdapter(window, () => state.pads as never, () => state.now, event => { events.push(event); return { ok: true, value: undefined } as never; }, () => state.focused, () => undefined);
 const run_frame = () => { const [id, callback] = [...frames][0] ?? []; if (id === undefined || !callback) return false; frames.delete(id); callback(); return true; };
 const fire = (type: string) => listeners.get(type)?.forEach(listener => listener());
 return { adapter, state, events, run_frame, fire, listeners, pending: () => frames.size, requests: () => frame_requests };
}
const pad = (axes: number[] = [0, 0], pressed = false) => ({ connected: true, axes, buttons: [{ pressed }] });

describe('gamepad adapter', () => {
 it('should not run a frame loop while no gamepad is attached', () => {
  const env = environment();
  env.adapter.set_active(true);
  expect(env.pending()).toBe(0); expect(env.requests()).toBe(0);
 });
 it('should start sampling when a gamepad connects and stop when it disconnects', () => {
  const env = environment();
  env.adapter.set_active(true);
  env.state.pads = [pad([1, 0])];
  env.fire('gamepadconnected');
  expect(env.pending()).toBe(1);
  env.run_frame();
  expect(env.events[0]).toMatchObject({ kind: 'joystick', x: 1, y: 0 });
  expect(env.pending()).toBe(1);
  env.state.pads = [];
  env.fire('gamepaddisconnected');
  env.run_frame();
  expect(env.events.at(-1)).toMatchObject({ kind: 'joystick', x: 0, y: 0, pressed: false });
  expect(env.pending()).toBe(0);
 });
 it('should sample at once when a gamepad is already attached and the surface becomes active', () => {
  const env = environment();
  env.state.pads = [pad()];
  env.adapter.set_active(true);
  expect(env.pending()).toBe(1);
  env.adapter.set_active(false);
  expect(env.pending()).toBe(0);
 });
 it('should require a fresh press after focus returns with the activation button held', () => {
  const env = environment();
  const attached = pad();
  env.state.pads = [attached];
  env.adapter.set_active(true);
  env.run_frame();
  attached.buttons[0]!.pressed = true;
  env.run_frame();
  expect(env.events.at(-1)).toMatchObject({ kind: 'joystick', pressed: true });

  env.state.focused = false;
  env.run_frame();
  expect(env.events.at(-1)).toMatchObject({ kind: 'joystick', pressed: false });
  const count = env.events.length;
  env.state.focused = true;
  env.run_frame();
  expect(env.events).toHaveLength(count);

  attached.buttons[0]!.pressed = false;
  env.run_frame();
  attached.buttons[0]!.pressed = true;
  env.run_frame();
  expect(env.events).toHaveLength(count + 1);
  expect(env.events.at(-1)).toMatchObject({ kind: 'joystick', pressed: true });
  env.adapter.dispose();
 });
 it('should remove its listeners and frame on dispose', () => {
  const env = environment();
  env.state.pads = [pad()];
  env.adapter.set_active(true);
  env.adapter.dispose();
  expect(env.pending()).toBe(0);
  expect([...env.listeners.values()].every(set => set.size === 0)).toBe(true);
  env.fire('gamepadconnected'); expect(env.pending()).toBe(0);
 });
});
