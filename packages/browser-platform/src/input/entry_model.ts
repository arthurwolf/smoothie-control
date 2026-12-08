import type { ControlScheme } from '@smoothie-control/contracts';

/**
 * Text entry screen state machine (DESIGN docs/wifi-setup/DESIGN.md section 1, "Entry screen modes").
 * Host chrome, not core content: it is the TypeScript twin of firmware/components/sc_platform/display/entry_model.cpp.
 * Both are replayed against contracts/fixtures/entry-screen-v0.1.jsonl and must behave identically, including every
 * rectangle: layout uses integer arithmetic (plus IEEE sqrt/ceil/floor) only, never CSS flexbox or grid.
 * The draft is append/backspace only; the cursor is always at the end.
 */
export type EntryMode = 'grid' | 'scan';
export type EntryCharset = 'text' | 'ssid' | 'password' | 'hostname' | 'number';
export type EntryOp = 'next' | 'previous' | 'select' | 'up' | 'down' | 'left' | 'right' | 'back' | 'backspace' | 'done' | 'text' | 'replace' | 'pick' | 'tick';
export type EntryOutcome = 'editing' | 'committed' | 'cancelled';
export type EntryKind = 'character' | 'space' | 'backspace' | 'done' | 'cancel' | 'shift' | 'page' | 'group' | 'back';
type ShiftState = 'off' | 'once' | 'lock';

export interface EntryConfig {
 readonly mode: EntryMode;
 readonly charset: EntryCharset;
 readonly secret: boolean;
 /** Unicode scalars; clamped to 4096 (the byte limit is also 4096). */
 readonly max_length: number;
 readonly title: string;
 readonly initial: string;
}
export interface EntryStep { readonly op: EntryOp; readonly text?: string; readonly index?: number; readonly now_ms?: number }
export interface EntryBox { readonly x: number; readonly y: number; readonly w: number; readonly h: number }
export interface EntryCell { readonly label: string; readonly box: EntryBox; readonly selected: boolean; readonly kind: EntryKind }
/** Everything a host paints; geometry comes only from the model. */
export interface EntryView {
 readonly title: string; readonly draft: string; readonly counter: string; readonly hint: string;
 readonly title_box: EntryBox; readonly draft_box: EntryBox; readonly counter_box: EntryBox; readonly hint_box: EntryBox;
 readonly cells: readonly EntryCell[];
 readonly level: number;
 readonly mode: EntryMode;
}

export const REVEAL_MS = 1000;
const BYTE_LIMIT = 4096;
const BULLET = '•';
const ZERO_BOX: EntryBox = { x: 0, y: 0, w: 0, h: 0 };

export function default_entry_config(partial: Partial<EntryConfig> = {}): EntryConfig {
 return { mode: 'grid', charset: 'text', secret: false, max_length: 256, title: '', initial: '', ...partial };
}

/**
 * Scan only when the controls cannot move in 2D and the user is not touching: encoder/two-button without touch;
 * with touch present the opening gesture decides (touch = grid, buttons/wheel = scan).
 */
export function derive_entry_mode(scheme: ControlScheme, touch_present: boolean, opened_by_pointer: boolean): EntryMode {
 const buttons = scheme === 'encoder' || scheme === 'two_button';
 if (!buttons) return 'grid';
 if (!touch_present) return 'scan';
 return opened_by_pointer ? 'grid' : 'scan';
}
export function entry_charset_from(name: string | undefined, numeric_input: boolean): EntryCharset {
 if (numeric_input || name === 'number') return 'number';
 if (name === 'ssid' || name === 'password' || name === 'hostname') return name;
 return 'text';
}
function accepts(charset: EntryCharset, v: number): boolean {
 if (charset === 'number') return (v >= 0x30 && v <= 0x39) || v === 0x2e || v === 0x2d || v === 0x2b || v === 0x65 || v === 0x45;
 if (charset === 'hostname') return (v >= 0x30 && v <= 0x39) || (v >= 0x61 && v <= 0x7a) || (v >= 0x41 && v <= 0x5a) || v === 0x2d;
 return v >= 0x20 && v !== 0x7f;
}
/** Unicode scalars of a string; lone surrogates (malformed text) come out as single units in the D800-DFFF range. */
/** Bounds-checked element access: layout indices are invariants of the model, so a miss is a defect, not input. */
function at<T>(items: readonly T[], index: number): T {
 const value = items[index];
 if (value === undefined) throw new RangeError(`entry model index ${index} outside ${items.length} items`);
 return value;
}
function scalars_of(text: string): number[] { return Array.from(text, ch => ch.codePointAt(0) as number); }
export function entry_scalar_count(text: string): number { return scalars_of(text).length; }
export function entry_byte_length(text: string): number { return new TextEncoder().encode(text).length; }
export function valid_entry_text(text: string, max_scalars: number, charset: EntryCharset): boolean {
 if (entry_byte_length(text) > BYTE_LIMIT) return false;
 let count = 0;
 for (const v of scalars_of(text)) {
  if ((v >= 0xd800 && v <= 0xdfff) || !accepts(charset, v) || ++count > max_scalars) return false;
 }
 return true;
}
export function erase_last_scalar(text: string): string {
 const all = Array.from(text);
 all.pop();
 return all.join('');
}
function tail(text: string, count: number): string { const all = Array.from(text); return all.length <= count ? text : all.slice(all.length - count).join(''); }
function head(text: string, count: number): string { return Array.from(text).slice(0, count).join(''); }

interface Key { readonly label: string; readonly text: string; readonly kind: EntryKind; readonly weight: number }
interface Entry { readonly label: string; readonly text: string; readonly chars: readonly string[]; readonly kind: EntryKind }

export class EntryModel {
 private readonly cfg: EntryConfig;
 private draft_text = '';
 private mode_value: EntryMode;
 private outcome_value: EntryOutcome = 'editing';
 private reveal_until = 0;
 private page = 0;
 private shift: ShiftState = 'off';
 private compact_command_rows = false;
 private row = 0;
 private col = 0;
 private level_value = 1;
 private group = 0;
 private item = 0;

 constructor(config: EntryConfig) {
  this.cfg = { ...config, max_length: Math.min(config.max_length, BYTE_LIMIT) };
  this.mode_value = this.cfg.mode;
  if (valid_entry_text(this.cfg.initial, this.cfg.max_length, this.cfg.charset)) this.draft_text = this.cfg.initial;
 }
 clone(): EntryModel {
  const copy = new EntryModel(this.cfg);
  Object.assign(copy, this);
  return copy;
 }
 get draft(): string { return this.draft_text; }
 get outcome(): EntryOutcome { return this.outcome_value; }
 get mode(): EntryMode { return this.mode_value; }
 get level(): number { return this.level_value; }
 get config(): EntryConfig { return this.cfg; }
 reveal_active(now_ms: number): boolean { return this.cfg.secret && now_ms < this.reveal_until; }
 set_mode(mode: EntryMode): void {
  this.mode_value = mode;
  this.level_value = 1;
  this.group = this.item = 0;
  this.row = this.col = 0;
 }

 /** Match the grid to the viewport while keeping the same selected key. */
 set_viewport({ width, height, round }: { width: number; height: number; round: boolean }): void {
  const compact = !round && width > 0 && width < 256 && height >= 208;
  if (compact === this.compact_command_rows) return;

  const old_rows = this.grid_rows();
  let index = this.col;
  for (let row = 0; row < this.row; ++row) index += at(old_rows, row).length;
  this.compact_command_rows = compact;
  for (const [row, keys] of this.grid_rows().entries()) {
   if (index < keys.length) {
    this.row = row;
    this.col = index;
    return;
   }
   index -= keys.length;
  }
 }

 private grid_rows(): Key[][] {
  const characters = (list: string, upper: boolean): Key[] => Array.from(list, ch => {
   const value = upper && ch >= 'a' && ch <= 'z' ? ch.toUpperCase() : ch;
   return { label: value, text: value, kind: 'character', weight: 10 } as Key;
  });
  const cancel: Key = { label: 'Esc', text: '', kind: 'cancel', weight: 10 };
  const done = (weight: number): Key => ({ label: 'Done', text: '', kind: 'done', weight });
  const backspace = (weight: number): Key => ({ label: 'Del', text: '', kind: 'backspace', weight });
  if (this.cfg.charset === 'number') {
   return [characters('12345', false), characters('67890', false), characters('.-+eE', false), [cancel, backspace(16), done(20)]];
  }
  if (this.cfg.charset === 'hostname') {
   return [characters('1234567890', false), characters('qwertyuiop', false), characters('asdfghjkl', false), characters('zxcvbnm-', false), [cancel, backspace(16), done(20)]];
  }
  const rows: Key[][] = [characters('1234567890', false)];
  if (this.page === 0) {
   const upper = this.shift !== 'off';
   rows.push(characters('qwertyuiop', upper), characters('asdfghjkl', upper), characters('zxcvbnm.-_', upper));
   rows.push([cancel, { label: this.shift === 'off' ? 'aA' : this.shift === 'once' ? 'Aa' : 'AA', text: '', kind: 'shift', weight: 12 },
    { label: '123', text: '', kind: 'page', weight: 12 }, { label: 'Space', text: ' ', kind: 'space', weight: 28 }, backspace(12), done(16)]);
  } else {
   rows.push(characters('!"#$%&\'()*+', false), characters(',-./:;<=>?@', false), characters('[\\]^_`{|}~', false));
   rows.push([cancel, { label: 'abc', text: '', kind: 'page', weight: 12 }, { label: 'Space', text: ' ', kind: 'space', weight: 32 }, backspace(14), done(18)]);
  }
  if (this.compact_command_rows) {
   const commands = rows.pop()!;
   for (let first = 0; first < commands.length; first += 3) rows.push(commands.slice(first, first + 3));
  }
  return rows;
 }
 private scan_entries(): Entry[] {
  const entries: Entry[] = [];
  const group = (label: string, chars: string): void => { entries.push({ label, text: '', chars: Array.from(chars), kind: 'group' }); };
  const leaf = (label: string, text: string, kind: EntryKind): void => { entries.push({ label, text, chars: [], kind }); };
  const tail_leaves = (): void => { leaf('Del', '', 'backspace'); leaf('Done', '', 'done'); leaf('Cancel', '', 'cancel'); };
  const lower = ['abc', 'def', 'ghi', 'jkl', 'mno', 'pqrs', 'tuv', 'wxyz'];
  if (this.cfg.charset === 'number') {
   group('123', '123'); group('456', '456'); group('789', '789'); group('0.-', '0.-'); group('+eE', '+eE');
   tail_leaves();
   return entries;
  }
  for (const chars of lower) group(chars, chars);
  if (this.cfg.charset === 'hostname') {
   group('0-4', '01234'); group('5-9', '56789');
   leaf('-', '-', 'character');
   tail_leaves();
   return entries;
  }
  for (const chars of lower) group(chars.toUpperCase(), chars.toUpperCase());
  group('0-4', '01234'); group('5-9', '56789');
  group('.,-_', '.,-_@/:;'); group('!?\'"', '!?\'"#$%&'); group('()[]', '()[]{}<>'); group('*+=^', '*+=^~|\\`');
  leaf('Space', ' ', 'space');
  tail_leaves();
  return entries;
 }

 private append(text: string, now_ms: number): void {
  if (!valid_entry_text(this.draft_text + text, this.cfg.max_length, this.cfg.charset)) return;
  this.draft_text += text;
  if (this.cfg.secret) this.reveal_until = now_ms + REVEAL_MS;
 }
 private activate_leaf(kind: EntryKind, text: string, now_ms: number): void {
  if (kind === 'done') this.outcome_value = 'committed';
  else if (kind === 'cancel') this.outcome_value = 'cancelled';
  else if (kind === 'backspace') this.draft_text = erase_last_scalar(this.draft_text);
  else {
   this.append(text, now_ms);
   this.group = this.item = 0;
  }
 }
 private activate_key(key: Key, now_ms: number): void {
  switch (key.kind) {
   case 'character':
    this.append(key.text, now_ms);
    if (this.shift === 'once') this.shift = 'off';
    break;
   case 'space': this.append(key.text, now_ms); break;
   case 'shift': this.shift = this.shift === 'off' ? 'once' : this.shift === 'once' ? 'lock' : 'off'; break;
   case 'page': {
    this.page = this.page ? 0 : 1;
    // Keep the cursor on the page toggle of the new page so one more press flips back.
    const rows = this.grid_rows();
    rows.forEach((row, r) => row.forEach((candidate, c) => { if (candidate.kind === 'page') { this.row = r; this.col = c; } }));
    break;
   }
   default: this.activate_leaf(key.kind, key.text, now_ms); break;
  }
 }
 private nearest(from: readonly Key[], from_col: number, to: readonly Key[]): number {
  let from_total = 0, to_total = 0, before = 0;
  for (const key of from) from_total += key.weight;
  for (const key of to) to_total += key.weight;
  for (let i = 0; i < from_col; ++i) before += at(from, i).weight;
  const center = 2 * before + at(from, from_col).weight; // over 2 * from_total, integers only
  let best = 0, best_distance = -1, accumulated = 0;
  to.forEach((key, i) => {
   const candidate = 2 * accumulated + key.weight;
   accumulated += key.weight;
   const distance = Math.abs(center * to_total - candidate * from_total);
   if (best_distance < 0 || distance < best_distance) { best_distance = distance; best = i; }
  });
  return best;
 }
 private clamp_cursor(): void {
  const rows = this.grid_rows();
  this.row = Math.min(this.row, rows.length - 1);
  this.col = Math.min(this.col, at(rows, this.row).length - 1);
 }

 apply(step: EntryStep): void {
  if (this.outcome_value !== 'editing' || step.op === 'tick') return;
  this.reveal_until = 0;
  const now = step.now_ms ?? 0;
  const text = step.text ?? '';
  const index = step.index ?? 0;
  switch (step.op) {
   case 'text': this.append(text, now); return;
   case 'replace': if (valid_entry_text(text, this.cfg.max_length, this.cfg.charset)) this.draft_text = text; return;
   case 'backspace': this.draft_text = erase_last_scalar(this.draft_text); return;
   case 'done': this.outcome_value = 'committed'; return;
   case 'back': this.outcome_value = 'cancelled'; return;
   default: break;
  }
  const forward = step.op === 'next' || step.op === 'right' || step.op === 'down';
  if (this.mode_value === 'scan') {
   const entries = this.scan_entries();
   const move = forward || step.op === 'previous' || step.op === 'left' || step.op === 'up';
   if (this.level_value === 1) {
    if (move) this.group = (this.group + entries.length + (forward ? 1 : entries.length - 1)) % entries.length;
    if (step.op === 'pick' && index < entries.length) this.group = index;
    if (step.op === 'select' || step.op === 'pick') {
     const entry = at(entries, this.group);
     if (entry.kind === 'group') { this.level_value = 2; this.item = 0; }
     else this.activate_leaf(entry.kind, entry.text, now);
    }
    return;
   }
   const chars = at(entries, this.group).chars;
   const count = chars.length + 1; // the last item is "< back"
   if (move) this.item = (this.item + count + (forward ? 1 : count - 1)) % count;
   if (step.op === 'pick' && index < count) this.item = index;
   if (step.op === 'select' || step.op === 'pick') {
    if (this.item === chars.length) { this.level_value = 1; this.item = 0; return; }
    this.append(at(chars, this.item), now);
    this.level_value = 1;
    this.group = this.item = 0;
   }
   return;
  }
  this.clamp_cursor();
  const rows = this.grid_rows();
  let total = 0, flat = 0;
  rows.forEach((row, r) => { if (r < this.row) flat += row.length; total += row.length; });
  flat += this.col;
  const place = (target: number): void => {
   for (let r = 0; r < rows.length; ++r) {
    if (target < at(rows, r).length) { this.row = r; this.col = target; return; }
    target -= at(rows, r).length;
   }
  };
  switch (step.op) {
   case 'left':
   case 'right': this.col = (this.col + at(rows, this.row).length + (step.op === 'right' ? 1 : at(rows, this.row).length - 1)) % at(rows, this.row).length; break;
   case 'up':
   case 'down': {
    const next_row = (this.row + rows.length + (step.op === 'down' ? 1 : rows.length - 1)) % rows.length;
    this.col = this.nearest(at(rows, this.row), this.col, at(rows, next_row));
    this.row = next_row;
    break;
   }
   case 'next':
   case 'previous': place((flat + total + (step.op === 'next' ? 1 : total - 1)) % total); break;
   case 'pick':
    if (index < total) { place(index); this.activate_key(at(at(rows, this.row), this.col), now); }
    break;
   case 'select': this.activate_key(at(at(rows, this.row), this.col), now); break;
   default: break;
  }
  if (this.outcome_value === 'editing') this.clamp_cursor(); // a page switch changes row lengths
 }

 /**
  * Preview-only: translates the position of a painted cell into the `index` of a `pick` step. Grid cells and second
  * level scan cells are already in pick order; the first scan level paints a five entry window centred on the
  * selection, so a click on window position k means entry (group + count + k - 2) % count. The firmware never picks
  * in scan mode, so the C++ twin has no equivalent.
  */
 pick_index_for_cell(cell: number): number {
  if (this.mode_value !== 'scan' || this.level_value !== 1) return cell;
  const count = this.scan_entries().length;
  return (this.group + count + cell - 2) % count;
 }

 /** Masked text: secret fields show one bullet per scalar, the last typed one revealed for REVEAL_MS. */
 visible_draft(now_ms: number): string {
  if (!this.cfg.secret) return this.draft_text;
  const count = entry_scalar_count(this.draft_text);
  const reveal = count > 0 && now_ms < this.reveal_until;
  const masked = BULLET.repeat(count - (reveal ? 1 : 0));
  return reveal ? masked + tail(this.draft_text, 1) : masked;
 }
 /** Entries on screen at the current level: grid keys of the page, or scan entries of the current level. */
 key_count(): number {
  if (this.mode_value === 'scan') {
   const entries = this.scan_entries();
   return this.level_value === 1 ? entries.length : at(entries, this.group).chars.length + 1;
  }
  return this.grid_rows().reduce((total, row) => total + row.length, 0);
 }
 /** Label of the focused key/group/character. */
 focus_label(): string {
  if (this.mode_value === 'scan') {
   const entries = this.scan_entries();
   if (this.level_value === 1) return at(entries, this.group).label;
   const chars = at(entries, this.group).chars;
   return this.item < chars.length ? at(chars, this.item) : '< back';
  }
  const rows = this.grid_rows();
  const row = Math.min(this.row, rows.length - 1);
  return at(at(rows, row), Math.min(this.col, at(rows, row).length - 1)).label;
 }
 /** Characters a focused scan group opens (level 1), the focused character (level 2) or the key text (grid). */
 focus_chars(): string {
  if (this.mode_value === 'scan') {
   const entries = this.scan_entries();
   const entry = at(entries, this.group);
   if (this.level_value === 1) return entry.kind === 'group' ? entry.chars.join('') : entry.text;
   return this.item < entry.chars.length ? at(entry.chars, this.item) : '';
  }
  const rows = this.grid_rows();
  const row = Math.min(this.row, rows.length - 1);
  return at(at(rows, row), Math.min(this.col, at(rows, row).length - 1)).text;
 }

 layout(width: number, height: number, round: boolean, now_ms: number, preedit = ''): EntryView {
  this.set_viewport({ width, height, round });
  if (width <= 0 || height <= 0) { width = height = 360; round = true; }
  const W = width, H = height, S = Math.min(W, H);
  const R = S / 2, cx = W / 2, cy = H / 2;
  const margin = round ? Math.max(4, Math.floor(S / 60)) : 8;
  const scaled = (v: number): number => Math.floor(v * S / 360);
  // Horizontal extent available to a band: the full width, or the chord at its worst (outermost) edge.
  const extent = (top: number, bottom: number): [number, number] => {
   if (!round) return [margin, W - margin];
   const d = Math.max(Math.abs(top - cy), Math.abs(bottom - cy));
   const half = d >= R ? 0 : Math.sqrt(R * R - d * d);
   return [Math.ceil(cx - half) + margin, Math.floor(cx + half) - margin];
  };
  const box_of = (top: number, bottom: number): EntryBox => {
   const span = extent(top, bottom);
   return { x: span[0], y: top, w: Math.max(1, span[1] - span[0]), h: bottom - top };
  };
  let title_top: number, title_bottom: number, draft_top: number, draft_bottom: number, counter_top: number, counter_bottom: number, area_top: number, area_bottom: number;
  const small_round_number = round && S >= 160 && S < 230 && this.cfg.charset === 'number';
  if (round) {
   title_top = scaled(28); title_bottom = scaled(50); draft_top = scaled(56); draft_bottom = scaled(90);
   counter_top = scaled(91); counter_bottom = scaled(103); area_top = scaled(108); area_bottom = scaled(292);
   if (small_round_number) {
    title_top = scaled(50); title_bottom = title_top + 14;
    draft_top = title_bottom + 1; draft_bottom = draft_top + 16;
    counter_top = draft_top; counter_bottom = draft_top + 14;
    area_top = draft_bottom + 2; area_bottom = scaled(315);
   } else if (S >= 230 && this.cfg.charset === 'number') {
    counter_bottom = Math.max(counter_bottom, counter_top + 14);
    area_top = Math.max(area_top, counter_bottom + 2);
   }
  } else {
   title_top = 4; title_bottom = 22; draft_top = 26; draft_bottom = draft_top + (H >= 200 ? 32 : 26);
   counter_top = draft_bottom + 1; counter_bottom = counter_top + 12; area_top = counter_bottom + 3; area_bottom = H - 4;
  }
  const title_box = box_of(title_top, title_bottom);
  let draft_box = box_of(draft_top, draft_bottom);
  let counter_box = box_of(counter_top, counter_bottom);
  const used = entry_scalar_count(this.draft_text);
  const counter = this.cfg.max_length - Math.min(this.cfg.max_length, used) <= 16 ? `${used}/${this.cfg.max_length}` : '';
  if (small_round_number && counter !== '') {
   counter_box = { ...counter_box, x: draft_box.x + draft_box.w - 34, w: 34 };
   draft_box = { ...draft_box, w: draft_box.w - 36 };
  }
  const title = head(this.cfg.title === '' ? 'Edit value' : this.cfg.title, Math.max(4, Math.trunc((title_box.w - 8) / (small_round_number ? 6 : 8))));
  const draft = tail(this.visible_draft(now_ms) + preedit, Math.max(4, Math.trunc((draft_box.w - 16) / 10))) + '|';
  const cells: EntryCell[] = [];
  // Places weighted cells in one row band; integer arithmetic keeps the C++ twin identical.
  const place = (items: readonly (readonly [string, number])[], kinds: readonly EntryKind[], selected: number, top: number, bottom: number, gap: number): void => {
   const span = extent(top, bottom);
   const count = items.length;
   let total = 0;
   for (const item of items) total += item[1];
   const available = (span[1] - span[0]) - gap * (count - 1);
   let prefix = 0;
   for (let i = 0; i < count; ++i) {
    const a = Math.floor(available * prefix / total);
    prefix += at(items, i)[1];
    const b = Math.floor(available * prefix / total);
    cells.push({ label: at(items, i)[0], box: { x: span[0] + gap * i + a, y: top, w: Math.max(1, b - a), h: bottom - top }, selected: i === selected, kind: at(kinds, i) });
   }
  };
  const result = (hint: string, hint_box: EntryBox): EntryView => ({ title, draft, counter, hint, title_box, draft_box, counter_box, hint_box, cells, level: this.level_value, mode: this.mode_value });
  if (this.mode_value === 'grid') {
   const rows = this.grid_rows();
   const gap = Math.max(2, Math.floor(S / 120)), count = rows.length;
   const row_height = Math.min(44, Math.trunc((area_bottom - area_top - gap * (count - 1)) / count));
   const selected_row = Math.min(this.row, rows.length - 1);
   for (let r = 0; r < count; ++r) {
    const items = at(rows, r).map(key => [key.label, small_round_number && key.kind === 'cancel' ? 14 : key.weight] as const);
    const kinds = at(rows, r).map(key => key.kind);
    const top = area_top + r * (row_height + gap);
    place(items, kinds, r === selected_row ? Math.min(this.col, at(rows, r).length - 1) : -1, top, top + row_height, gap);
   }
   return result('', ZERO_BOX);
  }
  const entries = this.scan_entries();
  let top: number, bottom: number, hint_box: EntryBox;
  if (round) {
   top = small_round_number ? area_top : scaled(128);
   bottom = small_round_number ? top + scaled(56) : scaled(184);
   hint_box = small_round_number ? box_of(bottom + 5, bottom + 19) : box_of(scaled(196), scaled(214));
  }
  else {
   const band = Math.min(48, area_bottom - area_top);
   top = area_top + Math.trunc((area_bottom - area_top - band) / 3);
   bottom = top + band;
   hint_box = box_of(bottom + 10, bottom + 28);
  }
  const hint = this.level_value === 1 ? 'Choose a group' : 'Choose a character';
  const items: (readonly [string, number])[] = [];
  const kinds: EntryKind[] = [];
  if (this.level_value === 1) {
   const count = entries.length;
   for (let k = 0; k < 5; ++k) {
    const entry = at(entries, (this.group + count + k - 2) % count);
    items.push([entry.label, 10]);
    kinds.push(entry.kind);
   }
   place(items, kinds, 2, top, bottom, 4);
   return result(hint, hint_box);
  }
  for (const ch of at(entries, this.group).chars) { items.push([ch, 10]); kinds.push('character'); }
  items.push(['< back', 20]);
  kinds.push('back');
  place(items, kinds, this.item, top, bottom, 4);
  return result(hint, hint_box);
 }
}
