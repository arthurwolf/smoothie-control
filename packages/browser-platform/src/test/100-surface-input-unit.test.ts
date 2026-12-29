import { afterEach, describe, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import type { InputEvent, RenderFrame, RenderNode, Result } from '@smoothie-control/contracts';
import { bind_focus } from '../input/focus_adapter';
import { bind_keyboard } from '../input/keyboard_adapter';
import { bind_pointer } from '../input/pointer_adapter';
import { bind_scroll } from '../input/scroll_adapter';

const cleanups: (() => void | Promise<void>)[] = [];
afterEach(async () => { for (const cleanup of cleanups.splice(0).reverse()) await cleanup(); });
const ok: Result<void> = { ok: true, value: undefined };
function node(id: string, kind: RenderNode['kind'], extra: Partial<RenderNode> = {}): RenderNode {
 const rect = { x: 0, y: 0, width: 100, height: 40 };
 return { id, kind, bounds: rect, clip: rect, style: {}, interaction: { enabled: true, focused: false, pressed: false, busy: false, unknown: false }, a11y: { label: id }, ...extra };
}
function frame(nodes: readonly RenderNode[], focus_id?: string): RenderFrame {
 return { revision: 1, screen_instance_id: 1, viewport: { width: 200, height: 100, scale: 1, shape: 'rect', safe_insets: { top: 0, right: 0, bottom: 0, left: 0 }, density: 1, orientation: 'landscape' }, nodes, dirty_regions: [], ...(focus_id ? { focus_id } : {}) };
}
/** Installs the DOM classes the adapters test with `instanceof`, restoring the globals afterwards. */
function environment(current: () => RenderFrame, zoom = 1) {
 const window = new Window({ url: 'https://browser-test.invalid' });
 const names = ['Element', 'HTMLElement', 'HTMLInputElement', 'HTMLTextAreaElement'] as const;
 const previous = names.map(name => [name, Object.getOwnPropertyDescriptor(globalThis, name)] as const);
 for (const name of names) Object.defineProperty(globalThis, name, { configurable: true, value: (window as unknown as Record<string, unknown>)[name] });
 const surface = window.document.createElement('div') as unknown as HTMLElement; window.document.body.append(surface as never);
 surface.getBoundingClientRect = () => ({ x: 0, y: 0, left: 0, top: 0, width: 200 * zoom, height: 100 * zoom, right: 200 * zoom, bottom: 100 * zoom, toJSON: () => ({}) }) as DOMRect;
 const frame_nodes = current();
 for (const item of frame_nodes.nodes) { const element = window.document.createElement(item.kind === 'canvas' || item.kind === 'svg' ? 'canvas' : 'div'); element.dataset.nodeId = item.id; surface.append(element as never); }
 cleanups.push(async () => {
  for (const [name, descriptor] of previous) { if (descriptor) Object.defineProperty(globalThis, name, descriptor); else Reflect.deleteProperty(globalThis, name); }
  await window.happyDOM.close();
 });
 const events: { event: InputEvent; key?: string }[] = [];
 const emit = (event: InputEvent, key?: string): Result<void> => { events.push({ event, ...(key ? { key } : {}) }); return ok; };
 let time = 0;
 return { window, surface, events, emit, now_ms: () => ++time };
}
const pointer = (window: Window, type: string, target: unknown, init: Record<string, unknown>) => {
 const event = new window.PointerEvent(type, { bubbles: true, cancelable: true, pointerId: 1, ...init });
 (target as { dispatchEvent(event: unknown): boolean }).dispatchEvent(event);
 return event;
};
const kinds = (events: { event: InputEvent }[]) => events.map(item => item.event.kind);

it('ignores focus echoed by painting but forwards native focus on a different node', () => {
 const env = environment(() => frame([node('painted', 'button'), node('requested', 'button')], 'painted'));
 cleanups.push(bind_focus(env));
 const painted = env.surface.querySelector<HTMLElement>('[data-node-id="painted"]')!;
 const requested = env.surface.querySelector<HTMLElement>('[data-node-id="requested"]')!;
 painted.dataset.focused = 'true';
 requested.dataset.focused = 'false';
 painted.dispatchEvent(new env.window.FocusEvent('focusin', { bubbles: true }) as unknown as Event);
 expect(env.events).toEqual([]);
 requested.dispatchEvent(new env.window.FocusEvent('focusin', { bubbles: true }) as unknown as Event);
 expect(env.events.map(item => item.event)).toEqual([
  { kind: 'focus', node_id: 'requested', source: 'platform', timestamp: 1, repeat: false },
 ]);
});

describe('canvas pointer capture', () => {
 const board = () => frame([node('board', 'canvas'), node('plain', 'container')], 'board');
 it('should forward press, drag and release in surface coordinates and capture the pointer', () => {
  const { window, surface, events, emit, now_ms } = environment(board, 2);
  const captured: number[] = [];
  (surface as unknown as { setPointerCapture: (id: number) => void }).setPointerCapture = id => { captured.push(id); };
  cleanups.push(bind_pointer({ surface, frame: board, now_ms, emit }));
  const canvas = surface.querySelector('[data-node-id="board"]');
  pointer(window, 'pointerdown', canvas, { clientX: 20, clientY: 10, pointerType: 'mouse', button: 0 });
  pointer(window, 'pointermove', canvas, { clientX: 100, clientY: 60, pointerType: 'mouse' });
  pointer(window, 'pointerup', canvas, { clientX: 100, clientY: 60, pointerType: 'mouse' });
  expect(kinds(events)).toEqual(['pointer_down', 'pointer_move', 'pointer_up']);
  // The surface is shown at 2x CSS zoom, so client pixels map back to half the coordinates.
  expect(events[0]?.event).toMatchObject({ x: 10, y: 5 });
  expect(events[1]).toMatchObject({ key: 'pointer:1', event: { x: 50, y: 30 } });
  expect(captured).toEqual([1]);
 });
 it('should keep a touch drag on a canvas as a drag instead of converting it to scrolling', () => {
  const { window, surface, events, emit, now_ms } = environment(board);
  cleanups.push(bind_pointer({ surface, frame: board, now_ms, emit }));
  const canvas = surface.querySelector('[data-node-id="board"]');
  pointer(window, 'pointerdown', canvas, { clientX: 10, clientY: 10, pointerType: 'touch' });
  pointer(window, 'pointermove', canvas, { clientX: 80, clientY: 10, pointerType: 'touch' });
  pointer(window, 'pointermove', canvas, { clientX: 120, clientY: 30, pointerType: 'touch' });
  pointer(window, 'pointerup', canvas, { clientX: 120, clientY: 30, pointerType: 'touch' });
  expect(kinds(events)).toEqual(['pointer_down', 'pointer_move', 'pointer_move', 'pointer_up']);
 });
 it('should still turn a touch drag on a plain node into scrolling', () => {
  const { window, surface, events, emit, now_ms } = environment(board);
  cleanups.push(bind_pointer({ surface, frame: board, now_ms, emit }));
  const plain = surface.querySelector('[data-node-id="plain"]');
  pointer(window, 'pointerdown', plain, { clientX: 10, clientY: 10, pointerType: 'touch' });
  pointer(window, 'pointermove', plain, { clientX: 10, clientY: 60, pointerType: 'touch' });
  expect(kinds(events)).toEqual(['pointer_down', 'pointer_cancel', 'scroll']);
 });
 it('cancels a touch hold after moving across blank panel space', () => {
  const { window, surface, events, emit, now_ms } = environment(board);
  cleanups.push(bind_pointer({ surface, frame: board, now_ms, emit }));
  pointer(window, 'pointerdown', surface, { clientX: 10, clientY: 10, pointerType: 'touch' });
  pointer(window, 'pointermove', surface, { clientX: 30, clientY: 10, pointerType: 'touch' });
  pointer(window, 'pointermove', surface, { clientX: 10, clientY: 10, pointerType: 'touch' });
  expect(kinds(events)).toEqual(['pointer_down', 'pointer_cancel']);
 });
 it('opens screen context only for handled secondary clicks on the panel', () => {
  const { window, surface, events, emit, now_ms } = environment(board);
  let opened = 0;
  cleanups.push(bind_pointer({ surface, frame: board, now_ms, emit, open_context_menu: () => ++opened === 1 }));
  const context = () => new window.MouseEvent('contextmenu', { button: 2, bubbles: true, cancelable: true });
  const panel = surface as unknown as ReturnType<typeof window.document.createElement>;
  expect(panel.dispatchEvent(context())).toBe(false);
  expect(panel.dispatchEvent(context())).toBe(true);
  const input = window.document.createElement('input');
  panel.append(input);
  expect(input.dispatchEvent(context())).toBe(true);
  expect(window.document.body.dispatchEvent(context())).toBe(true);
  expect(opened).toBe(2);
  expect(events).toEqual([]);
 });
 it('should ignore secondary mouse buttons', () => {
  const { window, surface, events, emit, now_ms } = environment(board);
  cleanups.push(bind_pointer({ surface, frame: board, now_ms, emit }));
  pointer(window, 'pointerdown', surface.querySelector('[data-node-id="board"]'), { clientX: 10, clientY: 10, pointerType: 'mouse', button: 2 });
  expect(events).toEqual([]);
 });
 it('should cancel the gesture when the pointer capture is lost', () => {
  const { window, surface, events, emit, now_ms } = environment(board);
  cleanups.push(bind_pointer({ surface, frame: board, now_ms, emit }));
  const canvas = surface.querySelector('[data-node-id="board"]');
  pointer(window, 'pointerdown', canvas, { clientX: 10, clientY: 10, pointerType: 'mouse', button: 0 });
  pointer(window, 'pointercancel', canvas, { clientX: 10, clientY: 10, pointerType: 'mouse' });
  expect(kinds(events)).toEqual(['pointer_down', 'pointer_cancel']);
 });
});

describe('semantic button activation across focus scrolling', () => {
 it('should retain button release coordinates relative to a focus-scrolled target', () => {
  let moved=false;const current=()=>frame([node('chosen','button',{bounds:{x:0,y:moved?50:0,width:100,height:40},clip:{x:0,y:0,width:200,height:100}})]);
  const {window,surface,events,emit,now_ms}=environment(current);
  cleanups.push(bind_pointer({surface,frame:current,now_ms,emit:(event,key)=>{const result=emit(event,key);if(event.kind==='pointer_down')moved=true;return result;}}));
  const chosen=surface.querySelector('[data-node-id="chosen"]');
  pointer(window,'pointerdown',chosen,{clientX:10,clientY:10,pointerType:'mouse',button:0});
  pointer(window,'pointerup',chosen,{clientX:10,clientY:10,pointerType:'mouse'});
  expect(events.at(-1)?.event).toMatchObject({kind:'pointer_up',x:10,y:60});
 });
 it('should keep release outside the original button as an outside coordinate', () => {
  let moved=false;const current=()=>frame([node('chosen','button',{bounds:{x:0,y:moved?50:0,width:100,height:40}})]);
  const {window,surface,events,emit,now_ms}=environment(current);
  cleanups.push(bind_pointer({surface,frame:current,now_ms,emit:(event,key)=>{const result=emit(event,key);if(event.kind==='pointer_down')moved=true;return result;}}));
  const chosen=surface.querySelector('[data-node-id="chosen"]');
  pointer(window,'pointerdown',chosen,{clientX:10,clientY:10,pointerType:'mouse',button:0});
  pointer(window,'pointerup',chosen,{clientX:150,clientY:10,pointerType:'mouse'});
  expect(events.at(-1)?.event).toMatchObject({kind:'pointer_up',x:150,y:10});
 });
 it('should focus the semantic click target before activating it', () => {
  const current=()=>frame([node('first','button'),node('chosen','button')],'first');
  const {window,surface,events,emit,now_ms}=environment(current);
  cleanups.push(bind_pointer({surface,frame:current,emit,now_ms}));
  surface.querySelector('[data-node-id="chosen"]')!.dispatchEvent(new window.MouseEvent('click',{bubbles:true,detail:0}) as never);
  expect(events.map(item=>item.event)).toMatchObject([{kind:'focus',node_id:'chosen'},{kind:'activate'}]);
 });
});

describe('wheel, keyboard and encoder style adjustment', () => {
 const wheel = (window: Window, target: unknown, deltaY: number) => {
  const event = new window.WheelEvent('wheel', { bubbles: true, cancelable: true, deltaY, deltaMode: 0 });
  (target as { dispatchEvent(event: unknown): boolean }).dispatchEvent(event);
  return event;
 };
 it('should turn the wheel over the focused canvas into one adjust step per notch', () => {
  const current = () => frame([node('board', 'canvas', { interaction: { enabled: true, focused: true, pressed: false, busy: false, unknown: false } })], 'board');
  const { window, surface, events, emit, now_ms } = environment(current);
  cleanups.push(bind_scroll({ surface, frame: current, now_ms, emit }));
  const canvas = surface.querySelector('[data-node-id="board"]');
  expect(wheel(window, canvas, 120).defaultPrevented).toBe(true);
  wheel(window, canvas, -40);
  expect(events.map(item => item.event)).toMatchObject([{ kind: 'adjust', delta: -1 }, { kind: 'adjust', delta: 1 }]);
 });
 it('should scroll instead when the canvas is not focused or the node is not a surface', () => {
  const current = () => frame([node('board', 'canvas'), node('list', 'list')], 'list');
  const { window, surface, events, emit, now_ms } = environment(current);
  cleanups.push(bind_scroll({ surface, frame: current, now_ms, emit }));
  wheel(window, surface.querySelector('[data-node-id="board"]'), 100);
  expect(events.at(-1)?.event.kind).toBe('scroll');
 });
 it('should forward wheel intent over a disabled control without adjusting it', () => {
  const interaction = { enabled: false, focused: false, pressed: false, busy: false, unknown: false };
  const current = () => frame([node('disabled-canvas', 'canvas', { interaction })], 'disabled-canvas');
  const { window, surface, events, emit, now_ms } = environment(current);
  cleanups.push(bind_scroll({ surface, frame: current, now_ms, emit }));
  wheel(window, surface.querySelector('[data-node-id="disabled-canvas"]'), 100);
  expect(events.map(item => item.event)).toMatchObject([{ kind: 'scroll', node_id: 'disabled-canvas', dx: 0, dy: 100 }]);
 });
 const key = (window: Window, surface: HTMLElement, init: Record<string, unknown>) => {
  const event = new window.KeyboardEvent('keydown', { bubbles: true, cancelable: true, ...init });
  (surface as unknown as { dispatchEvent(event: unknown): boolean }).dispatchEvent(event);
  return event;
 };
 it('should step a focused canvas with plus, minus and page keys, ten steps with shift', () => {
  const current = () => frame([node('board', 'canvas'), node('go', 'button')], 'board');
  const { window, surface, events, emit, now_ms } = environment(current);
  cleanups.push(bind_keyboard({ surface, frame: current, now_ms, emit }));
  key(window, surface, { key: '+' }); key(window, surface, { key: '-' }); key(window, surface, { key: 'PageUp', shiftKey: true }); key(window, surface, { key: 'PageDown' });
  expect(events.map(item => item.event)).toMatchObject([{ kind: 'adjust', delta: 1 }, { kind: 'adjust', delta: -1 }, { kind: 'adjust', delta: 10 }, { kind: 'adjust', delta: -1 }]);
 });
 it('should not hijack plus and minus on other focused controls', () => {
  const current = () => frame([node('go', 'button')], 'go');
  const { window, surface, events, emit, now_ms } = environment(current);
  cleanups.push(bind_keyboard({ surface, frame: current, now_ms, emit }));
  key(window, surface, { key: '+' });
  expect(events.map(item => item.event.kind)).toEqual(['key']);
 });
 it('should keep horizontal adjustment when a value control has focus', () => {
  const current = () => frame([node('value', 'toggle')], 'value');
  const { window, surface, events, emit, now_ms } = environment(current);
  cleanups.push(bind_keyboard({ surface, frame: current, now_ms, emit }));
  key(window, surface, { key: 'ArrowRight' });
  expect(events.at(-1)?.event).toMatchObject({ kind: 'adjust', delta: 1 });
  key(window, surface, { key: 'ArrowLeft' });
  expect(events.at(-1)?.event).toMatchObject({ kind: 'adjust', delta: -1 });
 });
 it('should send spatial arrows on buttons and reach interactive svg surfaces with Tab but skip inert ones', () => {
  const current = () => frame([node('first', 'button'), node('inert', 'svg'), node('live', 'svg', { interactive: true }), node('last', 'button')], 'first');
  const { window, surface, events, emit, now_ms } = environment(current);
  cleanups.push(bind_keyboard({ surface, frame: current, now_ms, emit }));
  key(window, surface, { key: 'ArrowRight' });
  expect(events.at(-1)?.event).toMatchObject({ kind: 'focus_move', direction: 'right' });
  key(window, surface, { key: 'ArrowDown' });
  expect(events.at(-1)?.event).toMatchObject({ kind: 'focus_move', direction: 'down' });
  const tab = key(window, surface, { key: 'Tab' });
  expect(tab.defaultPrevented).toBe(true);
  expect(events.at(-1)?.event.kind).toBe('focus_next');
  // With focus on the last interactive node, Tab leaves the surface instead of trapping focus.
  const at_end = () => frame([node('first', 'button'), node('inert', 'svg'), node('live', 'svg', { interactive: true }), node('last', 'button')], 'last');
  const second = environment(at_end);
  cleanups.push(bind_keyboard({ surface: second.surface, frame: at_end, now_ms: second.now_ms, emit: second.emit }));
  expect(key(second.window, second.surface, { key: 'Tab' }).defaultPrevented).toBe(false);
  expect(second.events).toEqual([]);
 });
 it('should not count an inert svg as a Tab stop', () => {
  const current = () => frame([node('only', 'button'), node('inert', 'svg')], 'only');
  const { window, surface, events, emit, now_ms } = environment(current);
  cleanups.push(bind_keyboard({ surface, frame: current, now_ms, emit }));
  expect(key(window, surface, { key: 'Tab' }).defaultPrevented).toBe(false);
  expect(events).toEqual([]);
 });
});
