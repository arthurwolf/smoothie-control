import { afterEach, describe, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import type { RenderFrame, RenderNode, ScError, TextMeasureRequest, ThemeTokens } from '@smoothie-control/contracts';
import { lay_out_text, type TextLayoutPort } from '../render/text_layout';
import { TextMeasurement } from '../render/text_measurement';
import { SceneRenderer } from '../render/scene_renderer';
import type { AssetCache } from '../render/asset_cache';

/** Monospace measurer: every Unicode scalar is 8 px wide, so widths are exact in the assertions. */
const CHAR = 8;
const measure = (text: string): number => [...text].length * CHAR;
const lay = (text: string, max_chars: number, extra: Parameters<typeof lay_out_text>[1] extends infer O ? Partial<O> : never = {}) =>
 lay_out_text(text, { max_width: max_chars * CHAR, ...extra }, measure);

describe('text breaking (components-v0.1 section 10.2)', () => {
 it('should break words greedily and consume the space at a break', () => {
  const laid = lay('one two three four five', 10, { wrap: 'word' });
  expect(laid.lines).toEqual(['one two', 'three four', 'five']);
  expect(laid.total_lines).toBe(3);
  expect(laid.widest).toBe(10 * CHAR);
 });
 it('should break a word longer than the width by scalar, counting astral scalars once', () => {
  expect(lay('abcdefghij', 4, { wrap: 'word' }).lines).toEqual(['abcd', 'efgh', 'ij']);
  expect(lay('a\u{1F600}\u{1F600}\u{1F600}\u{1F600}b', 3, { wrap: 'word' }).lines).toEqual(['a\u{1F600}\u{1F600}', '\u{1F600}\u{1F600}b']);
  expect(lay('ab verylongword', 5, { wrap: 'word' }).lines).toEqual(['ab', 'veryl', 'ongwo', 'rd']);
 });
 it('should break at any scalar in char mode and keep spaces', () => {
  expect(lay('ab cd ef', 4, { wrap: 'char' }).lines).toEqual(['ab c', 'd ef']);
 });
 it('should treat a line feed as a hard break in word and char mode but not in none mode', () => {
  expect(lay('x\ny', 20, { wrap: 'word' }).lines).toEqual(['x', 'y']);
  expect(lay('x\n\ny', 20, { wrap: 'char' }).lines).toEqual(['x', '', 'y']);
  expect(lay('x\r\ny', 20, { wrap: 'word' }).lines).toEqual(['x', 'y']);
  const none = lay('one\ntwo three', 4, { wrap: 'none' });
  expect(none.lines).toEqual(['one two three']);
  expect(none.total_lines).toBe(1);
 });
 it('should keep the pre-Wave-6 algorithm byte for byte when wrap is absent', () => {
  // Whitespace stays attached to the line it ends: the next line starts with the space (legacy quirk, locked on purpose).
  expect(lay('hello world foo', 11).lines).toEqual(['hello world', ' foo']);
  expect(lay('abcdefghij', 4).lines).toEqual(['abcd', 'efgh', 'ij']);
  expect(lay('a\nb', 20).lines).toEqual(['a', 'b']);
 });
 it('should clamp to max_lines, report the full count and put the ellipsis on the last visible line', () => {
  const clipped = lay('one two three four five', 10, { wrap: 'word', max_lines: 2 });
  expect(clipped.lines).toEqual(['one two', 'three four']);
  expect(clipped.total_lines).toBe(3);
  const ellipsized = lay('one two three four five', 10, { wrap: 'word', max_lines: 2, overflow: 'ellipsis' });
  expect(ellipsized.lines).toEqual(['one two', 'three f...']);
  expect(ellipsized.widest).toBeLessThanOrEqual(10 * CHAR);
  // Nothing was cut, so no ellipsis.
  expect(lay('one two', 10, { wrap: 'word', max_lines: 2, overflow: 'ellipsis' }).lines).toEqual(['one two']);
 });
 it('should ellipsize an unwrapped line that is wider than the box', () => {
  expect(lay('a very long single line', 10, { wrap: 'none', overflow: 'ellipsis' }).lines).toEqual(['a very...']);
  expect(lay('a very long single line', 10, { wrap: 'none' }).lines).toEqual(['a very long single line']);
  expect(lay('abcdefghijkl', 8).lines.length).toBe(2);
  expect(lay('ab', 2, { wrap: 'none', overflow: 'ellipsis' }).lines).toEqual(['ab']);
 });
 it('should survive degenerate widths and empty text', () => {
  expect(lay('', 10, { wrap: 'word' }).lines).toEqual(['']);
  expect(lay('abc', 0, { wrap: 'word' }).lines).toEqual(['a', 'b', 'c']);
  expect(lay('abc', 0, { wrap: 'char', max_lines: 1, overflow: 'ellipsis' }).lines).toEqual(['...']);
 });
});

const theme = { id: 'fake', text: { body: { size: 16, weight: 400, line_height: 1.5 }, title: { size: 24, weight: 700, line_height: 1.25 } }, colors: {}, focus: { color: '#ffffff', width: 2 } } as unknown as ThemeTokens;
function fake_document(font_log: string[] = [], measure_width = measure) {
 const context = { font: '', measureText: (text: string) => { font_log.push(context.font); return { width: measure_width(text), actualBoundingBoxAscent: 11 }; } };
 return { createElement: () => ({ getContext: () => context }) } as unknown as Document;
}
const request = (extra: Partial<TextMeasureRequest> = {}): TextMeasureRequest => ({ text: 'one two three four five', text_role: 'body', max_width: 10 * CHAR, theme_id: 'fake', generation: 0, ...extra });

describe('browser measurement port', () => {
 it('should retain a single line when the engine snaps a fractional intrinsic width', () => {
  const port = new TextMeasurement(fake_document([], text => [...text].length * CHAR + 0.005), theme, () => undefined, () => undefined);
  for (const text of ['unknown', 'Reported job state']) {
   const measured = port.measure_text(request({ text, max_width: 256, wrap: 'word' }));
   if (!measured.ok) throw new Error('Expected a measured width');
   const width = Math.round(measured.value.width * 64) / 64;
   expect(port.layout(text, theme.text.body!, { max_width: width, wrap: 'word' })?.lines).toEqual([text]);
   expect(port.layout(text, theme.text.body!, { max_width: width - 1 / 64, wrap: 'word' })?.lines.length).toBeGreaterThan(1);
  }
 });
 it('should return lines and line_height and honor wrap and max_lines', () => {
  const port = new TextMeasurement(fake_document(), theme, () => undefined, () => undefined);
  const wrapped = port.measure_text(request({ wrap: 'word' }));
  expect(wrapped.ok && wrapped.value).toMatchObject({ width: 10 * CHAR, height: 3 * 24, lines: 3, line_height: 24, baseline: 11 });
  const clamped = port.measure_text(request({ wrap: 'word', max_lines: 2 }));
  expect(clamped.ok && clamped.value).toMatchObject({ height: 2 * 24, lines: 3, line_height: 24 });
  const none = port.measure_text(request({ wrap: 'none', max_width: 16777216 }));
  expect(none.ok && none.value).toMatchObject({ width: 23 * CHAR, height: 24, lines: 1 });
  const hard = port.measure_text(request({ text: 'a\nb\nc', wrap: 'word', max_width: 100 * CHAR }));
  expect(hard.ok && hard.value).toMatchObject({ height: 3 * 24, lines: 3 });
 });
 it('should keep legacy requests (no wrap field) on the original breaking and cache by wrap and max_lines', () => {
  const port = new TextMeasurement(fake_document(), theme, () => undefined, () => undefined);
  const legacy = port.measure_text(request({ text: 'hello world foo', max_width: 11 * CHAR }));
  expect(legacy.ok && legacy.value).toMatchObject({ height: 2 * 24, lines: 2 });
  const same_text = request({ text: 'hello world foo', max_width: 11 * CHAR });
  const word = port.measure_text({ ...same_text, wrap: 'word' });
  const word_clamped = port.measure_text({ ...same_text, wrap: 'word', max_lines: 1 });
  expect(word.ok && word.value.height).toBe(2 * 24);
  expect(word_clamped.ok && word_clamped.value.height).toBe(24);
  const none = port.measure_text({ ...same_text, wrap: 'none' });
  expect(none.ok && none.value.height).toBe(24);
 });
 it('should measure with the same font the DOM is painted with and use the role size', () => {
  const log: string[] = [];
  const port = new TextMeasurement(fake_document(log), theme, () => undefined, () => undefined);
  port.measure_text(request({ text_role: 'title', wrap: 'word' }));
  expect(new Set(log)).toEqual(new Set(['700 24px system-ui, sans-serif']));
  const title = port.measure_text(request({ text_role: 'title', wrap: 'word', text: 'x' }));
  expect(title.ok && title.value.line_height).toBe(30);
 });
 it('should rebuild line counts after the theme changes and fail closed without a canvas', () => {
  let generation = 0;
  const port = new TextMeasurement(fake_document(), theme, () => undefined, () => { generation++; });
  port.measure_text(request({ wrap: 'word' }));
  port.set_theme({ ...theme, id: 'other', text: { ...theme.text, body: { size: 20, weight: 400, line_height: 2 } } } as unknown as ThemeTokens);
  expect(generation).toBe(1);
  const bigger = port.measure_text(request({ theme_id: 'other', wrap: 'word' }));
  expect(bigger.ok && bigger.value.line_height).toBe(40);
  const none = new TextMeasurement({ createElement: () => ({ getContext: () => null }) } as unknown as Document, theme, () => undefined, () => undefined);
  const refused = none.measure_text(request({ wrap: 'word' }));
  expect(refused.ok).toBe(false);
  expect(none.layout('x', { size: 16, weight: 400 }, { max_width: 10 })).toBeUndefined();
 });
 it('should expose the same lines to the renderer as it counted for the box', () => {
  const port = new TextMeasurement(fake_document(), theme, () => undefined, () => undefined);
  const counted = port.measure_text(request({ wrap: 'word', max_lines: 2 }));
  const painted = port.layout('one two three four five', { size: 16, weight: 400 }, { wrap: 'word', max_width: 10 * CHAR, max_lines: 2 });
  expect(counted.ok && counted.value.lines).toBe(painted?.total_lines);
  expect(painted?.lines.length).toBe(2);
 });
});

const cleanups: (() => void | Promise<void>)[] = [];
afterEach(async () => { for (const cleanup of cleanups.splice(0).reverse()) await cleanup(); });
function node(id: string, kind: RenderNode['kind'], extra: Partial<RenderNode> = {}): RenderNode {
 const rect = { x: 0, y: 0, width: 10 * CHAR, height: 72 };
 return { id, kind, bounds: rect, clip: rect, style: {}, interaction: { enabled: true, focused: false, pressed: false, busy: false, unknown: false }, a11y: { label: id }, ...extra };
}
const frame = (nodes: readonly RenderNode[]): RenderFrame => ({ revision: 1, viewport: { width: 200, height: 100, scale: 1, shape: 'rect', safe_insets: { top: 0, right: 0, bottom: 0, left: 0 }, density: 1, orientation: 'landscape' }, nodes, dirty_regions: [] });
function renderer_environment(with_layout: boolean) {
 const window = new Window({ url: 'https://browser-test.invalid' });
 cleanups.push(async () => { await window.happyDOM.close(); });
 const surface = window.document.createElement('div'); window.document.body.append(surface);
 const errors: ScError[] = [];
 const port = new TextMeasurement(fake_document(), theme, () => undefined, () => undefined);
 const layout: TextLayoutPort | undefined = with_layout ? port : undefined;
 const renderer = new SceneRenderer(surface as unknown as HTMLElement, {} as AssetCache, theme, error => errors.push(error), 1024, 4096, 16 * 1024 * 1024, layout);
 const element = (id: string) => surface.querySelector(`[data-node-id="${id}"]`) as unknown as HTMLElement;
 return { renderer, errors, element };
}

describe('scene renderer text', () => {
 it('should paint the lines the port counted, without letting the browser re-wrap', () => {
  const { renderer, element, errors } = renderer_environment(true);
  renderer.render(frame([node('wrapped', 'text', { text: 'one two three four five', text_wrap: 'word', text_max_lines: 2, text_overflow: 'ellipsis', text_align: 'center' })]));
  const wrapped = element('wrapped');
  expect(wrapped.textContent).toBe('one two\nthree f...');
  expect(wrapped.style.whiteSpace).toBe('pre');
  expect(wrapped.style.textAlign).toBe('center');
  expect(errors).toEqual([]);
 });
 it('should clip without an ellipsis by default and break at line feeds', () => {
  const { renderer, element } = renderer_environment(true);
  renderer.render(frame([
   node('clipped', 'text', { text: 'one two three four five', text_wrap: 'word', text_max_lines: 2 }),
   node('hard', 'value', { text: 'p\nq\nr', text_wrap: 'word' }),
   node('single', 'button', { text: 'a\nb', text_wrap: 'none', text_align: 'end' }),
  ]));
  expect(element('clipped').textContent).toBe('one two\nthree four');
  expect(element('hard').textContent).toBe('p\nq\nr');
  expect(element('single').textContent).toBe('a b');
  expect(element('single').style.textAlign).toBe('end');
 });
 it('should leave nodes without Wave 6 fields on the legacy CSS path and not force alignment on a wrapped node that set none', () => {
  const { renderer, element } = renderer_environment(true);
  renderer.render(frame([node('legacy', 'button', { text: 'one two three four five' }), node('plain', 'button', { text: 'one two three four five', text_wrap: 'word' })]));
  expect(element('legacy').textContent).toBe('one two three four five');
  expect(element('legacy').style.whiteSpace).toBe('pre-wrap');
  expect(element('plain').style.whiteSpace).toBe('pre');
  expect(element('plain').style.textAlign).toBe('');
 });
 it('should reset presentation when a node loses its Wave 6 fields on a later frame', () => {
  const { renderer, element } = renderer_environment(true);
  renderer.render(frame([node('a', 'text', { text: 'one two three', text_wrap: 'word', text_align: 'center' })]));
  renderer.render({ ...frame([node('a', 'text', { text: 'one two three' })]), revision: 2 });
  expect(element('a').style.whiteSpace).toBe('pre-wrap');
  expect(element('a').style.textAlign).toBe('');
  expect(element('a').textContent).toBe('one two three');
 });
 it('should fall back to the plain text when the host has no canvas layout', () => {
  const { renderer, element } = renderer_environment(false);
  renderer.render(frame([node('a', 'text', { text: 'one two three four five', text_wrap: 'word', text_max_lines: 2, text_overflow: 'ellipsis' })]));
  expect(element('a').textContent).toBe('one two three four five');
  expect(element('a').style.whiteSpace).toBe('pre-wrap');
 });
 it('should show Unknown for an unknown value regardless of wrapping fields', () => {
  const { renderer, element } = renderer_environment(true);
  renderer.render(frame([node('a', 'value', { text: '12', text_wrap: 'word', interaction: { enabled: true, focused: false, pressed: false, busy: false, unknown: true } })]));
  expect(element('a').textContent).toBe('Unknown');
 });
 it('should keep the third filename on its own row even while the list is partially clipped', () => {
  const { renderer, element } = renderer_environment(false);
  const list_items = ['gear.gcode','gear-rev2.gcode','cover.gcode'].map(text=>({key:text,text}));
  renderer.render(frame([node('files','list',{
   list_items, bounds:{x:0,y:-36,width:160,height:108}, clip:{x:0,y:0,width:160,height:72},
  })]));
  const rows=Array.from(element('files').children) as HTMLElement[];
  expect(rows.map(row=>row.style.lineHeight)).toEqual(['36px','36px','36px']);
  expect(rows[1]?.style.whiteSpace).toBe('nowrap');
  expect(rows[2]?.dataset.itemKey).toBe('cover.gcode');
 });
 it('should keep list options attached through repaints with the same keys', () => {
  const { renderer, element } = renderer_environment(false);
  const first = { key: 'first', text: 'First' };
  const second = { key: 'second', text: 'Second' };
  renderer.render(frame([node('list', 'list', { list_items: [first, second], selected_key: first.key })]));
  const list = element('list');
  const first_option = list.children[0];
  const second_option = list.children[1];

  renderer.render({ ...frame([node('list', 'list', {
   list_items: [first, { ...second, text: 'Second updated' }], selected_key: second.key,
  })]), revision: 2 });
  expect(list.children[0] === first_option).toBe(true);
  expect(list.children[1] === second_option).toBe(true);
  expect(first_option.getAttribute('aria-selected')).toBe('false');
  expect(second_option.getAttribute('aria-selected')).toBe('true');
  expect(second_option.textContent).toBe('Second updated');
  expect(list.getAttribute('aria-activedescendant')).toBe('runtime-option-list-second');

  renderer.render({ ...frame([node('list', 'list', { list_items: [second] })]), revision: 3 });
  expect(list.children).toHaveLength(1);
  expect(list.children[0].textContent).toBe('Second');
  expect(list.getAttribute('aria-activedescendant')).toBeNull();
 });
 it('should keep button content clear of the hint gutter and reset it when the node loses the field', () => {
  const { renderer, element } = renderer_environment(true);
  renderer.render(frame([node('legacy', 'button', { text: 'Settings', content_inset_right: 24 }), node('wrapped', 'button', { text: 'Settings', text_wrap: 'word', content_inset_right: 24 })]));
  expect(element('legacy').style.paddingRight).toBe('24px');
  expect(element('wrapped').style.paddingRight).toBe('24px');
  renderer.render({ ...frame([node('legacy', 'button', { text: 'Settings' }), node('wrapped', 'button', { text: 'Settings', text_wrap: 'word' })]), revision: 2 });
  expect(element('legacy').style.paddingRight).toBe('');
  expect(element('wrapped').style.paddingRight).toBe('0px');
 });
});
