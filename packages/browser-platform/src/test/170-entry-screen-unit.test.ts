import { describe, expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import {
 EntryModel, default_entry_config, derive_entry_mode, entry_byte_length, entry_charset_from, entry_scalar_count, erase_last_scalar, valid_entry_text,
 type EntryBox, type EntryCharset, type EntryMode, type EntryOp, type EntryView,
} from '../input/entry_model';
import { EntryOverlay, EntryScreenController } from '../input/entry_screen';
import type { ControlScheme, InputEvent, RenderFrame } from '@smoothie-control/contracts';

/** Replays contracts/fixtures/entry-screen-v0.1.jsonl, the same file firmware/tests/host/entry.test.cpp replays. */
interface FixtureStep {
 op: EntryOp; text?: string; hex?: string; index?: number; t?: number; times?: number;
 draft?: string; focus?: string; keys?: number; level?: number; display?: string; outcome?: string; scalars?: number; bytes?: number;
}
interface FixtureCase { kind: 'case'; name: string; config: { mode: EntryMode; charset: EntryCharset; secret: boolean; max_length: number; initial: string; title?: string }; steps: FixtureStep[]; expect: { draft?: string; outcome: string } }
interface FixtureCost { kind: 'cost'; text: string; scan_next: number; scan_bidi: number; flat_next: number; flat_bidi: number }
const fixture_text = await Bun.file(new URL('../../../../contracts/fixtures/entry-screen-v0.1.jsonl', import.meta.url)).text();
const rows = fixture_text.split('\n').filter(line => line.startsWith('{')).map(line => JSON.parse(line) as { kind: string });
const cases = rows.filter((row): row is FixtureCase => row.kind === 'case');
const costs = rows.filter((row): row is FixtureCost => row.kind === 'cost');
const flat_order = (rows.find(row => row.kind === 'flat_order') as unknown as { order: string }).order;

function bytes_to_text(hex: string): string | undefined {
 const bytes = new Uint8Array((hex.match(/../g) ?? []).map(pair => parseInt(pair, 16)));
 try { return new TextDecoder('utf-8', { fatal: true, ignoreBOM: true }).decode(bytes); } catch { return undefined; }
}

describe('entry screen fixture replay', () => {
 it('should cover grid, scan, secret, limit and UTF-8 behaviour', () => {
  expect(cases.length).toBeGreaterThanOrEqual(25);
  expect(costs.length).toBeGreaterThanOrEqual(4);
  expect(Array.from(flat_order).length).toBe(95);
 });
 for (const entry of cases) {
  it(`should replay ${entry.name}`, () => {
   const model = new EntryModel(default_entry_config({ ...entry.config }));
   let now = 0;
   entry.steps.forEach((step, i) => {
    now = step.t ?? now;
    const where = `${entry.name} step ${i + 1} (${step.op})`;
    let text = step.text ?? '';
    let rejected = false;
    if (step.hex !== undefined) {
     const decoded = bytes_to_text(step.hex);
     if (decoded === undefined) rejected = true; else text = decoded;
    }
    // Malformed UTF-8 cannot reach a string host; the native side rejects the same bytes.
    if (!rejected) for (let n = 0; n < (step.times ?? 1); ++n) model.apply({ op: step.op, text, index: step.index ?? 0, now_ms: now });
    if (step.draft !== undefined) expect(model.draft, `${where} draft`).toBe(step.draft);
    if (step.focus !== undefined) expect(model.focus_label(), `${where} focus`).toBe(step.focus);
    if (step.keys !== undefined) expect(model.key_count(), `${where} keys`).toBe(step.keys);
    if (step.level !== undefined) expect(model.level, `${where} level`).toBe(step.level);
    if (step.display !== undefined) expect(model.visible_draft(now), `${where} display`).toBe(step.display);
    if (step.outcome !== undefined) expect(model.outcome as string, `${where} outcome`).toBe(step.outcome);
    if (step.scalars !== undefined) expect(entry_scalar_count(model.draft), `${where} scalars`).toBe(step.scalars);
    if (step.bytes !== undefined) expect(entry_byte_length(model.draft), `${where} bytes`).toBe(step.bytes);
   });
   if (entry.expect.draft !== undefined) expect(model.draft).toBe(entry.expect.draft);
   expect(model.outcome).toBe(entry.expect.outcome as 'editing' | 'committed' | 'cancelled');
  });
 }
});

/** Actions (next/previous/select presses) a scan user needs to type one character, starting from the first group. */
function scan_actions(character: string, both_directions: boolean): number {
 const model = new EntryModel(default_entry_config({ mode: 'scan' }));
 let total = 0;
 const go = (arrived: (m: EntryModel) => boolean): void => {
  let forward = 0, backward = 0;
  let probe = model.clone();
  while (!arrived(probe) && forward < 200) { probe.apply({ op: 'next' }); ++forward; }
  probe = model.clone();
  while (!arrived(probe) && backward < 200) { probe.apply({ op: 'previous' }); ++backward; }
  const use_back = both_directions && backward < forward;
  const count = use_back ? backward : forward;
  for (let n = 0; n < count; ++n) model.apply({ op: use_back ? 'previous' : 'next' });
  total += count;
 };
 go(m => m.level === 1 && m.focus_chars().includes(character));
 model.apply({ op: 'select' });
 ++total;
 if (model.level === 2) {
  go(m => m.focus_label() === character);
  model.apply({ op: 'select' });
  ++total;
 }
 expect(model.level === 1 && model.draft === character).toBe(true);
 return total;
}
describe('entry screen scan cost', () => {
 for (const row of costs) {
  it(`should type "${row.text}" in fewer actions than a flat scan`, () => {
   let scan_next = 0, scan_bidi = 0, flat_next = 0, flat_bidi = 0;
   const n = flat_order.length;
   for (const ch of row.text) {
    scan_next += scan_actions(ch, false);
    scan_bidi += scan_actions(ch, true);
    const i = flat_order.indexOf(ch);
    flat_next += i + 1;
    flat_bidi += Math.min(i, n - i) + 1;
   }
   expect({ scan_next, scan_bidi, flat_next, flat_bidi }).toEqual({ scan_next: row.scan_next, scan_bidi: row.scan_bidi, flat_next: row.flat_next, flat_bidi: row.flat_bidi });
   expect(scan_next).toBeLessThan(flat_next);
  });
 }
});

function check_view(view: EntryView, W: number, H: number, round: boolean, model: EntryModel, what: string): void {
 const cx = W / 2, cy = H / 2, radius = Math.min(W, H) / 2;
 const inside = (b: EntryBox, part: string): void => {
  if (b.w <= 0 || b.h <= 0) return;
  expect(b.x >= 0 && b.y >= 0 && b.x + b.w <= W && b.y + b.h <= H, `${what} ${part} outside viewport`).toBe(true);
  if (!round) return;
  for (const px of [b.x, b.x + b.w]) for (const py of [b.y, b.y + b.h]) expect(Math.hypot(px - cx, py - cy), `${what} ${part} corner`).toBeLessThanOrEqual(radius - 2);
 };
 inside(view.title_box, 'title'); inside(view.draft_box, 'draft'); inside(view.counter_box, 'counter'); inside(view.hint_box, 'hint');
 let selected = 0;
 view.cells.forEach((cell, i) => {
  inside(cell.box, 'cell');
  expect(cell.label.length > 0 && cell.box.w >= 14 && cell.box.h >= 18, `${what} cell ${cell.label} size`).toBe(true);
  const previous = view.cells[i - 1];
  if (previous && previous.box.y === cell.box.y) expect(previous.box.x + previous.box.w <= cell.box.x, `${what} overlap`).toBe(true);
  if (cell.selected) { ++selected; expect(cell.label).toBe(model.focus_label()); }
 });
 expect(selected, `${what} selected cells`).toBe(1);
 expect(view.draft.endsWith('|')).toBe(true);
}
describe('entry screen geometry', () => {
 const sizes = [{ w: 360, h: 360, round: true }, { w: 0, h: 0, round: false }, { w: 480, h: 320, round: false }, { w: 320, h: 240, round: false }, { w: 240, h: 240, round: true }];
 it('should keep every box on the panel, inside the circle on round displays', () => {
  const moves: EntryOp[] = ['tick', 'down', 'right', 'select', 'down', 'down', 'next', 'select', 'up', 'left', 'select', 'previous'];
  for (const size of sizes) {
   const W = size.w || 360, H = size.h || 360, round = size.w ? size.round : true;
   for (const mode of ['grid', 'scan'] as const) for (const charset of ['text', 'password', 'hostname', 'number'] as const) {
    const model = new EntryModel(default_entry_config({ mode, charset, secret: charset === 'password', max_length: 20, initial: '0123456789abcdefgh', title: 'Network name and a very long title that must be truncated' }));
    for (let s = 0; s <= 24; ++s) {
     check_view(model.layout(size.w, size.h, round, 0, 'ab'), W, H, round, model, `${mode} ${charset} ${W}x${H} step ${s}`);
     if (model.outcome !== 'editing') break;
     model.apply({ op: moves[s % 12]! });
    }
   }
  }
 });
 it('should default to the 360 round panel and show the counter only near the limit', () => {
  expect(new EntryModel(default_entry_config()).layout(0, 0, false, 0).title).toBe('Edit value');
  expect(new EntryModel(default_entry_config({ max_length: 20, initial: 'abcde' })).layout(360, 360, true, 0).counter).toBe('5/20');
  expect(new EntryModel(default_entry_config({ initial: 'abcde' })).layout(360, 360, true, 0).counter).toBe('');
 });
 it('should retain the numeric field and units on a small round panel without shrinking keys', () => {
  const view = new EntryModel(default_entry_config({ charset: 'number', title: 'X position mm', max_length: 5 })).layout(160, 160, true, 0);
  expect(view.title).toBe('X position mm');
  expect(view.title_box.h).toBeGreaterThanOrEqual(14);
  expect(view.title_box.w).toBeGreaterThanOrEqual(100);
  expect(view.title_box.y + view.title_box.h).toBeLessThanOrEqual(view.draft_box.y);
  expect(view.counter).toBe('0/5');
  expect(view.counter_box.h).toBeGreaterThanOrEqual(14);
  expect(view.draft_box.x + view.draft_box.w).toBeLessThanOrEqual(view.counter_box.x);
  expect(view.cells.every(cell => cell.box.h >= 18)).toBe(true);
  expect(view.cells.find(cell => cell.kind === 'cancel')!.box.w).toBeGreaterThanOrEqual(24);
  const boundary = new EntryModel(default_entry_config({ charset: 'number', title: 'X position mm', max_length: 5 })).layout(230, 230, true, 0);
  expect(boundary.counter_box.h).toBeGreaterThanOrEqual(14);
  expect(boundary.cells.every(cell => cell.box.y >= boundary.counter_box.y + boundary.counter_box.h)).toBe(true);
 });
 it('should wrap portrait keyboard commands without changing touch order, directional focus or the draft on resize', () => {
  const model = new EntryModel(default_entry_config({ charset: 'ssid', initial: 'Panel' }));
  const commands = model.layout(172, 640, false, 0).cells.slice(-6);
  expect(commands.map(cell => cell.label)).toEqual(['Esc', 'aA', '123', 'Space', 'Del', 'Done']);
  expect(commands[0]!.box.y).toBeLessThan(commands[3]!.box.y);
  expect(commands.every(cell => cell.box.w >= 32)).toBe(true);
  const wrapped_edge = model.layout(255, 208, false, 0).cells.slice(-6);
  expect(wrapped_edge[0]!.box.y).toBeLessThan(wrapped_edge[5]!.box.y);
  const wide_edge = model.layout(256, 208, false, 0).cells.slice(-6);
  expect(wide_edge[0]!.box.y).toBe(wide_edge[5]!.box.y);
  model.layout(172, 640, false, 0);

  model.apply({ op: 'previous' });
  expect(model.focus_label()).toBe('Done');
  model.apply({ op: 'right' });
  expect(model.focus_label()).toBe('Space');
  model.apply({ op: 'up' });
  expect(model.focus_label()).toBe('Esc');
  const landscape = model.layout(640, 172, false, 0).cells.slice(-6);
  expect(landscape[0]!.box.y).toBe(landscape[5]!.box.y);
  expect(model.focus_label()).toBe('Esc');
  expect(model.draft).toBe('Panel');

  model.set_viewport({ width: 172, height: 640, round: false });
  model.apply({ op: 'pick', index: model.key_count() - 4 });
  expect(model.focus_label()).toBe('abc');
  const symbols = model.layout(172, 640, false, 0).cells;
  expect(symbols.at(-5)!.box.y).toBeLessThan(symbols.at(-1)!.box.y);
  model.apply({ op: 'pick', index: symbols.length - 2 });
  expect(model.draft).toBe('Pane');
  model.apply({ op: 'pick', index: symbols.length - 1 });
  expect(model.outcome).toBe('committed');
 });
});

describe('entry screen helpers', () => {
 it('should derive the mode from the control scheme and the opening gesture', () => {
  expect(derive_entry_mode('cross', false, false)).toBe('grid');
  expect(derive_entry_mode('none', false, false)).toBe('grid');
  expect(derive_entry_mode('encoder', false, false)).toBe('scan');
  expect(derive_entry_mode('two_button', false, true)).toBe('scan');
  expect(derive_entry_mode('encoder', true, true)).toBe('grid');
  expect(derive_entry_mode('encoder', true, false)).toBe('scan');
 });
 it('should map a clicked scan window cell to the entry painted there', () => {
  const model = new EntryModel(default_entry_config({ mode: 'scan', charset: 'number', secret: false, title: 't', initial: '200' }));
  const labels = (): string[] => model.layout(240, 240, false, 0, '').cells.map(cell => cell.label);
  expect(labels()).toEqual(['Done', 'Cancel', '123', '456', '789']);
  // Position 1 is "Cancel" although it is entry 7: a click there must cancel, not open the first group.
  model.apply({ op: 'pick', index: model.pick_index_for_cell(1), now_ms: 0 });
  expect(model.outcome).toBe('cancelled');
  const again = new EntryModel(default_entry_config({ mode: 'scan', charset: 'number', secret: false, title: 't', initial: '' }));
  again.apply({ op: 'pick', index: again.pick_index_for_cell(3), now_ms: 0 }); // "456"
  expect(again.layout(240, 240, false, 0, '').cells.map(cell => cell.label)).toEqual(['4', '5', '6', '< back']);
  again.apply({ op: 'pick', index: again.pick_index_for_cell(1), now_ms: 0 }); // "5"
  expect(again.draft).toBe('5');
 });
 it('should validate text per charset and erase whole scalars', () => {
  expect(entry_charset_from('password', false)).toBe('password');
  expect(entry_charset_from('junk', false)).toBe('text');
  expect(entry_charset_from(undefined, true)).toBe('number');
  expect(valid_entry_text('', 0, 'text') && !valid_entry_text('a', 0, 'text')).toBe(true);
  expect(valid_entry_text('a\u0001', 8, 'text') || valid_entry_text('a\u007f', 8, 'text')).toBe(false);
  expect(valid_entry_text('é', 1, 'ssid')).toBe(true);
  expect(valid_entry_text('é', 1, 'hostname')).toBe(false);
  expect(valid_entry_text('a\ud800', 8, 'text')).toBe(false);
  expect(erase_last_scalar('a\u{1F600}')).toBe('a');
 });
 it('should keep the draft when the mode changes and report key counts per mode', () => {
  const model = new EntryModel(default_entry_config({ initial: 'keep' }));
  model.apply({ op: 'down' });
  model.set_mode('scan');
  expect([model.draft, model.mode, model.level, model.focus_label()]).toEqual(['keep', 'scan', 1, 'abc']);
  model.set_mode('grid');
  expect(model.focus_label()).toBe('1');
  expect(new EntryModel(default_entry_config()).key_count()).toBe(45);
  expect(new EntryModel(default_entry_config({ mode: 'scan' })).key_count()).toBe(26);
 });
});

/** The preview interceptor: opens on activate, consumes input, emits focus + text(replace) + activate on Done. */
describe('entry screen controller', () => {
 const field = { id: 'ssid', kind: 'text_input', bounds: { x: 10, y: 10, width: 100, height: 30 }, clip: { x: 10, y: 10, width: 100, height: 30 }, text: 'ab', max_length: 8, charset: 'ssid', interaction: { enabled: true, focused: true, pressed: false, busy: false, unknown: false }, a11y: { label: 'Network name' } };
 const frame = { revision: 1, viewport: { width: 360, height: 360, shape: 'round', scale: 1, density: 1, orientation: 'portrait', safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } }, nodes: [field], dirty_regions: [], focus_id: 'ssid' } as unknown as RenderFrame;
 const base = { source: 'keyboard' as const, timestamp: 0, repeat: false };
 function make(scheme: ControlScheme, current: RenderFrame | undefined = frame) {
  const emitted: InputEvent[] = [];
  const controller = new EntryScreenController({ now_ms: () => 0, emit: event => { emitted.push(event); return { ok: true, value: undefined }; }, controls: () => scheme, touch_present: false, frame: () => current, set_timeout: () => 1, clear_timeout: () => undefined, on_change: () => undefined });
  return { controller, emitted };
 }
 it('suspends an entry draft while an alarm takes input priority', () => {
  let current = frame;
  const controller = new EntryScreenController({ now_ms: () => 0, emit: () => ({ ok: true, value: undefined }), controls: () => 'cross', touch_present: false, frame: () => current, set_timeout: () => 1, clear_timeout: () => undefined, on_change: () => undefined });
  controller.intercept({ ...base, kind: 'activate' });
  controller.intercept({ ...base, kind: 'text', text: 'draft', edit_mode: 'replace' });
  expect(controller.draft).toBe('draft');
  current = { ...frame, nodes: ['~alarm.backdrop', '~alarm.panel', '~alarm.title', '~alarm.reason', '~alarm.unlock', '~alarm.home'].map(id => ({ ...field, id } as RenderFrame['nodes'][number])) };
  expect(controller.view()).toBeUndefined();
  expect(controller.intercept({ ...base, kind: 'activate' })).toBe(false);
  expect(controller.draft).toBe('draft');
  current = frame;
  expect(controller.view()).toBeDefined();
  expect(controller.draft).toBe('draft');
  controller.dispose();
 });
 it('should leave the native input alone without a control scheme', () => {
  const { controller } = make('none');
  expect(controller.intercept({ ...base, kind: 'activate' })).toBe(false);
  expect(controller.is_open).toBe(false);
 });
 it('should ignore activate on a non-text node', () => {
  const button = { ...frame, nodes: [{ ...field, kind: 'button' }] } as unknown as RenderFrame;
  expect(make('encoder', button).controller.intercept({ ...base, kind: 'activate' })).toBe(false);
 });
 it('should derive scan for a wheel and grid for arrows, with the draft and title from the node', () => {
  const wheel = make('encoder').controller;
  expect(wheel.intercept({ ...base, kind: 'activate' })).toBe(true);
  expect([wheel.mode, wheel.draft, wheel.view()?.title]).toEqual(['scan', 'ab', 'Network name']);
  const arrows = make('cross').controller;
  arrows.intercept({ ...base, kind: 'activate' });
  expect(arrows.mode).toBe('grid');
 });
 it('should retain the full field name for the accessible editor label', () => {
  const label = 'Extrusion feedrate mm per second';
  const description = 'The locally selected feedrate';
  const small = { ...frame, viewport: { ...frame.viewport, width: 160, height: 160 }, nodes: [{ ...field, a11y: { label, description } }] } as unknown as RenderFrame;
  const controller = make('cross', small).controller;
  controller.intercept({ ...base, kind: 'activate' });
  expect(controller.title).toBe(label);
  expect(controller.description).toBe(description);
 });
 it('should retain keys for draft edits and repaint selection and reopened fields', async () => {
  const window = new Window();
  const host = (window.document as unknown as Document).body;
  const { controller } = make('cross');
  const overlay = new EntryOverlay(host, controller, () => frame);
  try {
   controller.intercept({ ...base, kind: 'activate' });
   overlay.render();
   const first = host.querySelector('.entry-key');
   expect(first).not.toBeNull();
   controller.intercept({ ...base, kind: 'key', key: 'x', pressed: true, modifiers: [] });
   overlay.render();
   expect(host.querySelector('.entry-key')).toBe(first);
   expect(host.querySelector('.entry-draft')?.textContent).toBe(controller.view()?.draft);
   expect(host.querySelector('.entry-counter')?.textContent ?? '').toBe(controller.view()?.counter ?? '');
   controller.intercept({ ...base, kind: 'focus_move', direction: 'right' });
   overlay.render();
   expect(host.querySelector('.entry-key[data-selected="true"]')?.textContent)
    .toBe(controller.view()?.cells.find(cell => cell.selected)?.label);
   controller.cancel();
   overlay.render();
   expect(host.querySelector('.entry-draft')).toBeNull();
   controller.intercept({ ...base, kind: 'activate' });
   overlay.render();
   expect(host.querySelector('.entry-draft')?.textContent).toBe(controller.view()?.draft);
   expect(host.querySelector('.entry-key')).not.toBe(first);
  } finally {
   overlay.dispose();
   controller.dispose();
   await window.happyDOM.close();
  }
 });
 it('should type in grid mode and commit focus, text(replace), activate in order', () => {
  const { controller, emitted } = make('cross');
  controller.intercept({ ...base, kind: 'activate' });
  expect(controller.intercept({ ...base, kind: 'key', key: 'x', pressed: true, modifiers: [] })).toBe(true);
  expect(controller.intercept({ ...base, kind: 'key', key: 'x', pressed: false, modifiers: [] })).toBe(true);
  expect(controller.draft).toBe('abx');
  expect(emitted).toEqual([]);
  expect(controller.intercept({ ...base, kind: 'key', key: 'Enter', pressed: true, modifiers: [] })).toBe(true);
  expect(controller.is_open).toBe(false);
  expect(emitted.map(event => event.kind)).toEqual(['focus', 'text', 'activate']);
  expect(emitted[1]).toMatchObject({ kind: 'text', text: 'abx', edit_mode: 'replace' });
  expect(emitted[0]).toMatchObject({ kind: 'focus', node_id: 'ssid' });
 });
 it('releases the engine pointer capture when a tap opens the editor', () => {
  const { controller, emitted } = make('cross');
  const release = { ...base, kind: 'pointer_up', source: 'pointer', id: 1, x: 25, y: 25 } as const;
  expect(controller.intercept(release)).toBe(true);
  expect(controller.is_open).toBe(true);
  expect(emitted).toEqual([{ ...release, kind: 'pointer_cancel' }]);
  controller.cancel();
  expect(controller.intercept({ ...release, x: 200 })).toBe(false);
  expect(emitted).toHaveLength(1);
 });
 it('should default the length limit to 256 like the firmware when the node declares none', () => {
  const bare = { ...field, kind: 'number_input', text: '200', max_length: undefined, charset: undefined };
  const controller = make('encoder', { ...frame, nodes: [bare] } as unknown as RenderFrame).controller;
  controller.intercept({ ...base, kind: 'activate' });
  controller.pick(2); // first scan window position of "123" is 2; opens its characters
  controller.pick(0); // "1"
  expect(controller.draft).toBe('2001');
 });
 it('should discard the draft and emit nothing on back', () => {
  const { controller, emitted } = make('two_button');
  controller.intercept({ ...base, kind: 'activate' });
  controller.intercept({ ...base, kind: 'text', text: 'z' });
  expect(controller.intercept({ ...base, kind: 'back' })).toBe(true);
  expect(controller.is_open).toBe(false);
  expect(emitted).toEqual([]);
 });
 it('should type with the events the real adapters emit: focus_move, activate (Enter/Space) and back (Backspace/Escape)', () => {
  // keyboard_adapter.ts turns Enter/Space into activate and Backspace/Escape into back; use_controls.ts captures scheme keys first.
  const { controller, emitted } = make('cross');
  controller.intercept({ ...base, kind: 'activate' });
  const before = controller.view()?.cells.findIndex(cell => cell.selected);
  controller.intercept({ ...base, kind: 'focus_move', direction: 'right' });
  expect(controller.view()?.cells.findIndex(cell => cell.selected)).not.toBe(before);
  controller.intercept({ ...base, kind: 'activate' });
  expect(controller.draft?.length).toBe(3);
  expect(controller.intercept({ ...base, kind: 'back' })).toBe(true);
  expect([controller.is_open, emitted.length]).toEqual([false, 0]);
 });
 it('should step a scan wheel and commit through Done', () => {
  const { controller, emitted } = make('encoder');
  controller.intercept({ ...base, kind: 'activate' });
  controller.intercept({ ...base, kind: 'adjust', delta: 1 });
  controller.intercept({ ...base, kind: 'activate' });
  expect(controller.view()?.level).toBe(2);
  controller.intercept({ ...base, kind: 'activate' });
  expect(controller.draft?.length).toBe(3);
  controller.intercept({ ...base, kind: 'key', key: 'Enter', pressed: true, modifiers: [] });
  expect(emitted.map(event => event.kind)).toEqual(['focus', 'text', 'activate']);
 });
 it('should treat a DOM text event with replace mode as the whole draft, not an append', () => {
  const { controller } = make('cross');
  controller.intercept({ ...base, kind: 'activate' });
  for (const typed of ['a', 'ab', 'abc']) controller.intercept({ ...base, kind: 'text', text: typed, edit_mode: 'replace' });
  expect(controller.draft).toBe('abc');
 });
 it('should drop the editor and pass events through when its field disappears', () => {
  let current: RenderFrame | undefined = frame;
  const live = new EntryScreenController({ now_ms: () => 0, emit: () => ({ ok: true, value: undefined }), controls: () => 'cross', touch_present: false, frame: () => current, set_timeout: () => 1, clear_timeout: () => undefined, on_change: () => undefined });
  live.intercept({ ...base, kind: 'activate' });
  current = { ...frame, nodes: [] } as unknown as RenderFrame;
  expect(live.intercept({ ...base, kind: 'adjust', delta: 1 })).toBe(false);
  expect(live.is_open).toBe(false);
 });
});
