import { afterEach, describe, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import type { DrawPrimitive, RenderFrame, RenderNode, ScError, ThemeTokens } from '@smoothie-control/contracts';
import { draw_primitives } from '../render/canvas_primitives';
import { SceneRenderer } from '../render/scene_renderer';
import type { AssetCache } from '../render/asset_cache';

/** Records every canvas call and property write, in order, so tests assert exactly what the browser would be asked to draw. */
class RecordingContext {
 readonly calls: { name: string; args: unknown[] }[] = [];
 readonly properties: { name: string; value: unknown }[] = [];
 constructor() {
  const record = this.calls;
  const names = ['save', 'restore', 'beginPath', 'closePath', 'moveTo', 'lineTo', 'rect', 'roundRect', 'arc', 'ellipse', 'fill', 'stroke', 'fillRect', 'fillText', 'drawImage', 'clearRect', 'setTransform'];
  for (const name of names) Object.defineProperty(this, name, { value: (...args: unknown[]) => { record.push({ name, args }); } });
  Object.defineProperty(this, 'createLinearGradient', { value: (...args: number[]) => { const stops: [number, string][] = []; record.push({ name: 'createLinearGradient', args }); return { stops, addColorStop: (offset: number, color: string) => { stops.push([offset, color]); } }; } });
  for (const name of ['fillStyle', 'strokeStyle', 'lineWidth', 'lineCap', 'lineJoin', 'miterLimit', 'font', 'textAlign', 'textBaseline']) {
   let current: unknown;
   Object.defineProperty(this, name, { get: () => current, set: (value: unknown) => { current = value; this.properties.push({ name, value }); } });
  }
 }
 count(name: string): number { return this.calls.filter(call => call.name === name).length; }
 last(name: string): unknown[] { return [...this.calls].reverse().find(call => call.name === name)?.args ?? []; }
 last_property(name: string): unknown { return [...this.properties].reverse().find(item => item.name === name)?.value; }
}
const theme = { text: { body: { size: 16, weight: 400, line_height: 1.4 }, metric: { size: 28, weight: 700, line_height: 1.1 } }, colors: {}, focus: { color: '#ffffff', width: 2 } } as unknown as ThemeTokens;
function run(primitives: readonly DrawPrimitive[], image: (path: string) => CanvasImageSource | undefined = () => undefined) {
 const context = new RecordingContext();
 const result = draw_primitives({ context: context as unknown as CanvasRenderingContext2D, primitives, theme, max_primitives: 64, image });
 return { context, result };
}
const point = (x: number, y: number) => ({ x, y });

describe('final draw vocabulary on a recording canvas', () => {
 it('should fill rectangles and rounded rectangles with the resolved color', () => {
  const { context, result } = run([{ kind: 'rect', x: 1, y: 2, width: 30, height: 20, color: '#112233' }, { kind: 'rounded_rect', x: 0, y: 0, width: 10, height: 10, radius: 3, color: '#44556677' }]);
  expect(result.ok).toBe(true);
  expect(context.last('rect')).toEqual([1, 2, 30, 20]);
  expect(context.last('roundRect')).toEqual([0, 0, 10, 10, 3]);
  expect(context.properties.filter(item => item.name === 'fillStyle').map(item => item.value)).toEqual(['#112233', '#44556677']);
  expect(context.count('fill')).toBe(2);
 });
 it('should stroke lines and polylines, closing a polygon-style polyline', () => {
  const { context } = run([{ kind: 'line', points: [point(0, 0), point(5, 5)], color: '#ff0000', width: 2 }, { kind: 'polyline', points: [point(0, 0), point(4, 0), point(4, 4)], color: '#00ff00', width: 1, closed: true }]);
  expect(context.count('moveTo')).toBe(2);
  expect(context.count('lineTo')).toBe(3);
  expect(context.count('closePath')).toBe(1);
  expect(context.count('stroke')).toBe(2);
  expect(context.last_property('lineWidth')).toBe(1);
  expect(context.last_property('lineCap')).toBe('butt');
 });
 it('should convert arc and ring angles from degrees and honor the sweep direction', () => {
  const { context } = run([
   { kind: 'arc', x: 10, y: 10, radius: 8, color: '#ffffff', start_angle: 0, end_angle: 90 },
   { kind: 'arc', x: 10, y: 10, radius: 8, color: '#ffffff', start_angle: 90, end_angle: 0 },
  ]);
  const arcs = context.calls.filter(call => call.name === 'arc');
  expect(arcs[0]?.args).toEqual([10, 10, 8, 0, Math.PI / 2, false]);
  expect(arcs[1]?.args).toEqual([10, 10, 8, Math.PI / 2, 0, true]);
  // A pie goes center, edge, sweep, back to the center.
  expect(context.count('moveTo')).toBe(2);
  expect(context.count('closePath')).toBe(2);
 });
 it('should draw an arc of 360 degrees or more as a full disc', () => {
  const { context } = run([{ kind: 'arc', x: 0, y: 0, radius: 5, color: '#ffffff', start_angle: 0, end_angle: 720 }]);
  expect(context.last('arc')).toEqual([0, 0, 5, 0, Math.PI * 2]);
  expect(context.count('moveTo')).toBe(0);
 });
 it('should stroke a ring on the middle of its band so the outer radius stays exact', () => {
  const { context } = run([{ kind: 'ring', x: 20, y: 20, radius: 10, thickness: 4, color: '#abcdef', start_angle: -90, end_angle: 90 }]);
  expect(context.last('arc')).toEqual([20, 20, 8, -Math.PI / 2, Math.PI / 2, false]);
  expect(context.last_property('lineWidth')).toBe(4);
  expect(context.count('stroke')).toBe(1);
  const full = run([{ kind: 'ring', x: 0, y: 0, radius: 6, thickness: 100, color: '#abcdef' }]);
  // A band wider than the radius clamps to a disc instead of an inverted ring.
  expect(full.context.last_property('lineWidth')).toBe(6);
  expect(full.context.last('arc')).toEqual([0, 0, 3, 0, Math.PI * 2]);
 });
 it('should draw circles, ellipses and triangles', () => {
  const { context } = run([
   { kind: 'circle', x: 5, y: 6, radius: 4, color: '#111111' },
   { kind: 'ellipse', x: 7, y: 8, rx: 5, ry: 2, color: '#222222' },
   { kind: 'triangle', points: [point(0, 0), point(10, 0), point(5, 8)], color: '#333333' },
  ]);
  expect(context.last('ellipse')).toEqual([7, 8, 5, 2, 0, 0, Math.PI * 2]);
  expect(context.calls.find(call => call.name === 'arc')?.args).toEqual([5, 6, 4, 0, Math.PI * 2]);
  expect(context.count('closePath')).toBe(1);
  expect(context.count('fill')).toBe(3);
 });
 it('should fill consecutive same-color triangles as one path so shared edges leave no antialiasing seams', () => {
  const tri = (a: number, color: string) => ({ kind: 'triangle' as const, points: [point(a, 0), point(a + 10, 0), point(a + 5, 8)] as const, color });
  const batch = run([tri(0, '#333333'), tri(5, '#333333'), tri(10, '#333333')]);
  expect(batch.context.count('beginPath')).toBe(1);
  expect(batch.context.count('fill')).toBe(1);
  expect(batch.context.count('stroke')).toBe(0);
  expect(batch.context.count('moveTo')).toBe(3);
  expect(batch.context.last_property('fillStyle')).toBe('#333333');
  // Translucent colors batch too: one fill cannot double-blend an interior edge.
  const translucent = run([tri(0, '#33333380'), tri(5, '#33333380')]);
  expect(translucent.context.count('fill')).toBe(1);
  // A different color, or any other primitive, ends the batch and fills it with ITS color first.
  const mixed = run([tri(0, '#111111'), tri(5, '#222222'), { kind: 'rect', x: 0, y: 0, width: 4, height: 4, color: '#333333' }, tri(9, '#222222')]);
  expect(mixed.context.count('fill')).toBe(4);
  expect(mixed.context.properties.filter(item => item.name === 'fillStyle').map(item => item.value)).toEqual(['#111111', '#222222', '#333333', '#222222']);
 });
 it('should wind every batched triangle the same way so overlapping opposite windings cannot cancel into a hole', () => {
  const clockwise = [point(0, 0), point(10, 0), point(5, 8)] as const;
  const counter = [point(0, 0), point(5, 8), point(10, 0)] as const;
  const { context } = run([{ kind: 'triangle', points: clockwise, color: '#333333' }, { kind: 'triangle', points: counter, color: '#333333' }]);
  const moves = context.calls.filter(call => call.name === 'moveTo' || call.name === 'lineTo').map(call => point(call.args[0] as number, call.args[1] as number));
  const area = (corners: { x: number; y: number }[]) => corners.reduce((total, a, index) => { const b = corners[(index + 1) % corners.length]!; return total + a.x * b.y - b.x * a.y; }, 0);
  expect(Math.sign(area(moves.slice(0, 3)))).toBe(Math.sign(area(moves.slice(3, 6))));
  expect(area(moves.slice(0, 3))).not.toBe(0);
 });
 it('should build a linear gradient along the requested direction', () => {
  const horizontal = run([{ kind: 'gradient_rect', x: 2, y: 3, width: 40, height: 10, from: '#000000', to: '#ffffff', direction: 'horizontal' }]);
  expect(horizontal.context.last('createLinearGradient')).toEqual([2, 3, 42, 3]);
  expect((horizontal.context.last_property('fillStyle') as { stops: unknown[] }).stops).toEqual([[0, '#000000'], [1, '#ffffff']]);
  expect(horizontal.context.last('fillRect')).toEqual([2, 3, 40, 10]);
  const vertical = run([{ kind: 'gradient_rect', x: 2, y: 3, width: 40, height: 10, from: '#000000', to: '#ffffff', direction: 'vertical' }]);
  expect(vertical.context.last('createLinearGradient')).toEqual([2, 3, 2, 13]);
 });
 it('should map text anchor and baseline and use the themed font', () => {
  const { context } = run([
   { kind: 'text', x: 10, y: 20, text: 'plain', color: '#ffffff' },
   { kind: 'text', x: 10, y: 20, text: 'centered', text_role: 'metric', color: '#ffffff', anchor: 'middle', baseline: 'middle' },
   { kind: 'text', x: 10, y: 20, text: 'ended', color: '#ffffff', anchor: 'end', baseline: 'top' },
  ]);
  const aligns = context.properties.filter(item => item.name === 'textAlign').map(item => item.value);
  const baselines = context.properties.filter(item => item.name === 'textBaseline').map(item => item.value);
  expect(aligns).toEqual(['start', 'center', 'end']);
  expect(baselines).toEqual(['alphabetic', 'middle', 'top']);
  expect(context.properties.filter(item => item.name === 'font').map(item => item.value)).toEqual(['400 16px system-ui,sans-serif', '700 28px system-ui,sans-serif', '400 16px system-ui,sans-serif']);
  expect(context.count('fillText')).toBe(3);
 });
 it('should draw an image only when its asset is decoded', () => {
  const bitmap = {} as CanvasImageSource;
  const missing = run([{ kind: 'image', x: 0, y: 0, width: 8, height: 8, asset: 'icons/a.png' as never }]);
  expect(missing.context.count('drawImage')).toBe(0);
  const present = run([{ kind: 'image', x: 1, y: 2, width: 8, height: 9, asset: 'icons/a.png' as never }], () => bitmap);
  expect(present.context.last('drawImage')).toEqual([bitmap, 1, 2, 8, 9]);
 });
 it('should restore the canvas state even when a later primitive is rejected', () => {
  const { context, result } = run([{ kind: 'rect', x: 0, y: 0, width: 1, height: 1, color: '#ffffff' }, { kind: 'rect', x: 0, y: 0, width: Number.NaN, height: 1, color: '#ffffff' }]);
  expect(result.ok).toBe(false);
  expect(context.count('save')).toBe(1);
  expect(context.count('restore')).toBe(1);
 });
 it('should check all own numeric fields before validating the primitive colors', () => {
  const shape = {kind: 'rect' as const, x: 0, y: 1, width: 3, height: 4, color: 'invalid', extra: Infinity};
  const {result} = run([shape]);
  expect(result.ok).toBe(false);
  if (!result.ok) expect(result.error.code).toBe('draw_geometry');
 });
 it('should reject non-hex colors because canvas would silently keep the previous style', () => {
  for (const color of ['red', 'rgb(1,2,3)', '#12', 'url(x)', '']) {
   const { result } = run([{ kind: 'rect', x: 0, y: 0, width: 1, height: 1, color }]);
   expect(result.ok).toBe(false);
   if (!result.ok) expect(result.error.code).toBe('draw_color');
  }
  expect(run([{ kind: 'rect', x: 0, y: 0, width: 1, height: 1, color: '#00000000' }]).result.ok).toBe(true);
  expect(run([{ kind: 'gradient_rect', x: 0, y: 0, width: 1, height: 1, from: 'blue', to: '#ffffff', direction: 'horizontal' }]).result.ok).toBe(false);
 });
 it('should enforce the primitive and point limits', () => {
  const rect: DrawPrimitive = { kind: 'rect', x: 0, y: 0, width: 1, height: 1, color: '#ffffff' };
  const context = new RecordingContext() as unknown as CanvasRenderingContext2D;
  expect(draw_primitives({ context, primitives: [rect, rect, rect], theme, max_primitives: 2, image: () => undefined }).ok).toBe(false);
  const many = Array.from({ length: 5 }, (_, i) => point(i, i));
  expect(draw_primitives({ context, primitives: [{ kind: 'polyline', points: many, color: '#ffffff', width: 1 }], theme, max_primitives: 4, image: () => undefined }).ok).toBe(false);
  expect(draw_primitives({ context, primitives: [{ kind: 'circle', x: 0, y: 0, radius: 1e9, color: '#ffffff' }], theme, max_primitives: 4, image: () => undefined }).ok).toBe(false);
 });
});

const cleanups: (() => void | Promise<void>)[] = [];
afterEach(async () => { for (const cleanup of cleanups.splice(0).reverse()) await cleanup(); });
function node(id: string, kind: RenderNode['kind'], extra: Partial<RenderNode> = {}): RenderNode {
 const rect = { x: 0, y: 0, width: 100, height: 40 };
 return { id, kind, bounds: rect, clip: rect, style: {}, interaction: { enabled: true, focused: false, pressed: false, busy: false, unknown: false }, a11y: { label: id }, ...extra };
}
function frame(nodes: readonly RenderNode[], scale: number): RenderFrame {
 return { revision: 1, viewport: { width: 200, height: 100, scale, shape: 'rect', safe_insets: { top: 0, right: 0, bottom: 0, left: 0 }, density: 1, orientation: 'landscape' }, nodes, dirty_regions: [] };
}
function renderer_environment(contexts: Map<HTMLCanvasElement, RecordingContext>, zoom = 1, assets = {} as AssetCache) {
 const window = new Window({ url: 'https://browser-test.invalid' });
 cleanups.push(async () => { await window.happyDOM.close(); });
 const prototype = window.HTMLCanvasElement.prototype as unknown as { getContext: (this: HTMLCanvasElement) => unknown };
 prototype.getContext = function (this: HTMLCanvasElement) { let context = contexts.get(this); if (!context) { context = new RecordingContext(); contexts.set(this, context); } return context; };
 const surface = window.document.createElement('div'); window.document.body.append(surface);
 surface.getBoundingClientRect = () => ({ x: 0, y: 0, left: 0, top: 0, width: 200 * zoom, height: 100 * zoom, right: 200 * zoom, bottom: 100 * zoom, toJSON: () => ({}) }) as never;
 const errors: ScError[] = [];
 const renderer = new SceneRenderer(surface as unknown as HTMLElement, assets, theme, error => errors.push(error));
 return { window, surface, renderer, errors };
}

describe('scene renderer surfaces', () => {
 it('should move focus without replacing the caption and repaint changes in nested fields', () => {
  const { surface, renderer } = renderer_environment(new Map());
  const first = node('choose', 'button', { text: 'Select' });
  const second = node('back', 'button', { text: 'Back' });
  renderer.render(frame([first, second], 1));
  const button = surface.querySelector('button')!;
  const child = button.firstChild;
  expect(child).toBeTruthy();
  const focused = { ...structuredClone(first), interaction: { ...first.interaction, focused: true } };
  renderer.render({ ...frame([focused, structuredClone(second)], 1), focus_id: first.id });
  expect(button.firstChild).toBe(child);
  expect(button.getAttribute('data-focused')).toBe('true');
  expect(button.tabIndex).toBe(0);
  const renamed = {
   ...first, text: 'Confirm', a11y: { label: 'Confirm choice' },
   interaction: { ...first.interaction, enabled: false, disabled_reason: 'Connecting' },
  };
  renderer.render(frame([renamed, second], 1));
  expect(button.textContent).toBe('Confirm');
  expect(button.disabled).toBe(true);
  expect(button.getAttribute('aria-description')).toBe('Connecting');
  expect(button.getAttribute('aria-label')).toBe('Confirm choice');
  renderer.render(frame([second, first], 1));
  expect(button.getAttribute('aria-description')).toBeNull();
  expect(button.disabled).toBe(false);
  expect(button.textContent).toBe('Select');
  expect(surface.lastElementChild).toBe(button);
  renderer.dispose();
 });
 it('should keep an active draft and restore the unchanged committed value on blur', () => {
  const { surface, renderer } = renderer_environment(new Map());
  const edit = node('edit', 'text_input', { text: 'saved', placeholder: 'Value', max_length: 12 });
  renderer.render(frame([edit], 1));
  const field = surface.querySelector('input')!;
  field.focus();
  field.value = 'draft';
  renderer.render(frame([structuredClone(edit)], 1));
  expect(field.value).toBe('draft');
  field.blur();
  renderer.render(frame([structuredClone(edit)], 1));
  expect(field.value).toBe('saved');
  renderer.render(frame([node('edit', 'text_input', { secret: true })], 1));
  expect(field.type).toBe('password');
  expect(field.hasAttribute('maxlength')).toBe(false);
  expect(field.value).toBe('');
  renderer.dispose();
 });
 it('should measure the surface once for backing stores and skip plain frames', () => {
  const { surface, renderer } = renderer_environment(new Map());
  const measure = surface.getBoundingClientRect.bind(surface);
  let reads = 0;
  surface.getBoundingClientRect = () => { reads++; return measure(); };
  expect(renderer.render(frame([node('one', 'button')], 1)).ok).toBe(true);
  expect(reads).toBe(0);
  expect(renderer.render(frame([node('a', 'canvas'), node('b', 'svg')], 2)).ok).toBe(true);
  expect(reads).toBe(1);
 });
 it('should reject a nonfinite clip even after encountering a negative width', () => {
  const { renderer } = renderer_environment(new Map());
  const bounds = { x: 0, y: 0, width: -1, height: 1 };
  const result = renderer.render(frame([node('one', 'button', { bounds }),
   node('two', 'button', { clip: { ...bounds, y: NaN } })], 1));
  expect(result.ok).toBe(false);
  if (!result.ok) expect(result.error.code).toBe('render_limit');
 });
 it('should reuse vector hints across buttons and refresh them after scale, color or theme changes', () => {
  const { window, surface, renderer, errors } = renderer_environment(new Map());
  let encoded = 0;
  window.HTMLCanvasElement.prototype.toDataURL = () => `data:image/png;base64,abc${++encoded}`;
  const buttons = [node('one', 'button'), node('two', 'button')];
  const paint = (owner: string, scale = 1, color = '#ff00ff'): void => {
   const hint = node('~hint.' + owner, 'canvas', {
    bounds: { x: 70, y: 5, width: 20, height: 20 }, decoration: true,
    draw: [{ kind: 'circle', x: 10, y: 10, radius: 5, color }],
   });
   expect(renderer.render(frame([...buttons, hint], scale)).ok).toBe(true);
  };
  paint('one');
  paint('two');
  expect(encoded).toBe(1);
  expect(surface.querySelector('button')!.style.backgroundImage).toBe('');
  paint('two', 2);
  expect(encoded).toBe(2);
  paint('two', 2, '#ff0000');
  expect(encoded).toBe(3);
  renderer.set_theme({ ...theme, colors: { ...theme.colors, foreground: '#112233' } });
  expect(encoded).toBe(4);
  expect(errors).toEqual([]);
  renderer.dispose();
 });
 it('should position a retained hint on a repainted owner and remove a zero-size hint', () => {
  const { window, surface, renderer } = renderer_environment(new Map());
  let encoded = 0;
  window.HTMLCanvasElement.prototype.toDataURL = () => `data:image/png;base64,abc${++encoded}`;
  const badge = node('~hint.run', 'canvas', {
   bounds: { x: 70, y: 5, width: 20, height: 20 }, decoration: true,
   draw: [{ kind: 'rect', x: 0, y: 0, width: 10, height: 10, color: '#112233' }],
  });
  const button = node('run', 'button', { text: 'Start' });
  renderer.render(frame([badge, button], 1));
  const owner = surface.querySelector('button')!;
  expect(owner.style.backgroundPosition).toBe('70px 5px');
  renderer.render(frame([structuredClone(badge), { ...button, bounds: { ...button.bounds, x: 17 } }], 1));
  expect(owner.style.backgroundPosition).toBe('53px 5px');
  expect(encoded).toBe(1);
  renderer.render(frame([{ ...badge, bounds: { ...badge.bounds, width: 0 } }, button], 1));
  expect(owner.style.backgroundImage).toBe('');
  renderer.render(frame([{ ...badge, decoration: undefined }, button], 1));
  expect(surface.querySelector('canvas')!.style.visibility).not.toBe('hidden');
  renderer.dispose();
 });
 it('should release a pending image exactly once after switching to a vector-only canvas', async () => {
  let complete!: () => void;
  const gate = new Promise<void>(resolve => { complete = resolve; });
  let released = 0;
  const assets = { acquire: async () => {
   await gate;
   return { ok: true, value: { asset: { image: {}, url: 'blob:fixture' }, release: () => { released++; } } };
  }} as unknown as AssetCache;
  const contexts = new Map<HTMLCanvasElement, RecordingContext>();
  const { renderer } = renderer_environment(contexts, 1, assets);
  renderer.set_interface_id('fixture');
  renderer.render(frame([node('art', 'canvas', { draw: [{ kind: 'image', asset: 'test.png', x: 3, y: 3, width: 3, height: 3 }] })], 1));
  renderer.render(frame([node('art', 'canvas', { draw: [{ kind: 'circle', x: 5, y: 5, radius: 2, color: '#112233' }] })], 1));
  complete();
  await new Promise(resolve => setTimeout(resolve, 0));
  const context = [...contexts.values()][0]!;
  expect(context.count('drawImage')).toBe(0);
  expect(context.count('arc')).toBe(1);
  renderer.dispose();
  expect(released).toBe(1);
 });
 it('should retain pending images and apply the latest geometry across revisions', async () => {
  const contexts = new Map<HTMLCanvasElement, RecordingContext>();
  let complete!: () => void;
  const gate = new Promise<void>(resolve => { complete = resolve; });
  let acquisitions = 0, releases = 0;
  const assets = { acquire: async () => {
   acquisitions++;
   await gate;
   return { ok: true, value: { asset: { image: {}, url: 'blob:fixture' }, release: () => { releases++; } } };
  }} as unknown as AssetCache;
  const { surface, renderer, errors } = renderer_environment(contexts, 1, assets);
  renderer.set_interface_id('fixture');
  const paint = (x: number) => renderer.render({ ...frame([
   node('canvas', 'canvas', { draw: [{ kind: 'image', asset: 'test.png', x, y: 1, width: 10, height: 10 }] }),
   node('button', 'button', { text: 'Open', asset: { interface_id: 'fixture', path: 'test.png' },
    icon_box: { x, y: 2, width: 10, height: 10 } }),
  ], 1), revision: x });
  paint(1); paint(3); paint(9);
  expect(acquisitions).toBe(2);
  complete();
  await new Promise(resolve => setTimeout(resolve, 0));
  const context = [...contexts.values()][0]!;
  expect(context.last('drawImage').slice(1)).toEqual([9, 1, 10, 10]);
  const icon = surface.querySelector('.runtime-button-image') as unknown as HTMLElement;
  expect(icon.style.left).toBe('9px');
  paint(9);
  expect(context.count('drawImage')).toBe(1);
  expect(errors).toEqual([]);
  renderer.dispose();
  expect(releases).toBe(2);
 });
 it('should retain a rotated caption when only accessibility metadata changes', () => {
  const { surface, renderer } = renderer_environment(new Map());
  const paint = (label: string) => renderer.render(frame([node('turn', 'button', { text_rotation: 90, text: 'Turn', a11y: { label } })], 1));
  paint('Before');
  const caption = surface.querySelector('.runtime-caption');
  expect(caption).not.toBeNull();
  paint('After');
  expect(surface.querySelector('.runtime-caption')).toBe(caption);
  expect(surface.querySelector('button')?.getAttribute('aria-label')).toBe('After');
 });
 it('should draw svg nodes as canvas draw lists without placeholder text', () => {
  const contexts = new Map<HTMLCanvasElement, RecordingContext>();
  const { surface, renderer, errors } = renderer_environment(contexts);
  const draw: DrawPrimitive[] = [{ kind: 'circle', x: 10, y: 10, radius: 5, color: '#ff00ff' }];
  expect(renderer.render(frame([node('picture', 'svg', { draw }), node('board', 'canvas', { draw })], 1)).ok).toBe(true);
  const picture = surface.querySelector('[data-node-id="picture"]') as unknown as HTMLElement;
  expect(picture.tagName).toBe('CANVAS');
  expect(picture.textContent).toBe('');
  expect([...contexts.values()].every(context => context.count('arc') === 1)).toBe(true);
  expect(contexts.size).toBe(2);
  expect(errors).toEqual([]);
 });
 it('should size the backing store by the host scale and keep CSS units exact', () => {
  const contexts = new Map<HTMLCanvasElement, RecordingContext>();
  const { surface, renderer } = renderer_environment(contexts);
  renderer.render(frame([node('board', 'canvas', { bounds: { x: 0, y: 0, width: 33.5, height: 20 }, draw: [] })], 2));
  const canvas = surface.querySelector('[data-node-id="board"]') as unknown as HTMLCanvasElement;
  expect(canvas.width).toBe(67);
  expect(canvas.height).toBe(40);
  const transform = contexts.get(canvas)!.last('setTransform') as number[];
  expect(transform[0]).toBeCloseTo(67 / 33.5, 10);
  expect(transform[3]).toBe(2);
 });
 it('should multiply the host scale by CSS zoom of the display stage, within the 4x cap', () => {
  const contexts = new Map<HTMLCanvasElement, RecordingContext>();
  const zoomed = renderer_environment(contexts, 1.5);
  zoomed.renderer.render(frame([node('board', 'canvas', { draw: [] })], 2));
  const canvas = zoomed.surface.querySelector('[data-node-id="board"]') as unknown as HTMLCanvasElement;
  expect(canvas.width).toBe(300);
  const capped = renderer_environment(new Map(), 3);
  capped.renderer.render(frame([node('board', 'canvas', { draw: [] })], 3));
  expect((capped.surface.querySelector('[data-node-id="board"]') as unknown as HTMLCanvasElement).width).toBe(400);
 });
 it('should count svg backing stores against the canvas memory limit', () => {
  const { renderer } = renderer_environment(new Map());
  const huge = { x: 0, y: 0, width: 5000, height: 5000 };
  const result = renderer.render(frame([node('picture', 'svg', { bounds: huge, clip: huge, draw: [] })], 1));
  expect(result.ok).toBe(false);
  if (!result.ok) expect(result.error.code).toBe('canvas_memory_limit');
 });
 it('should paint progress from themed tokens without built-in colors', () => {
  const themed = { ...theme, colors: { accent: '#10b981', raised: '#1f2937' } } as unknown as ThemeTokens;
  const contexts = new Map<HTMLCanvasElement, RecordingContext>();
  const { renderer, surface } = renderer_environment(contexts);
  renderer.set_theme(themed);
  renderer.render(frame([node('bar', 'progress', { value: 50, min: 0, max: 100, style: { background: '#00000000' } })], 1));
  const background = (surface.querySelector('[data-node-id="bar"]') as unknown as HTMLElement).style.background;
  expect(background).toContain('#10b981');
  expect(background).toContain('#1f2937');
  const bare = renderer_environment(new Map());
  bare.renderer.render(frame([node('bar', 'progress', { value: 50, min: 0, max: 100, style: { foreground: '#abcdef', background: '#654321' } })], 1));
  const plain = (bare.surface.querySelector('[data-node-id="bar"]') as unknown as HTMLElement).style.background;
  expect(plain).toContain('#abcdef');
  expect(plain).toContain('#654321');
 });
});
