import type { ControlScheme } from '@smoothie-control/contracts';

import { entry_operation } from '@smoothie-control/core';

/** Value adapter for the same C++ editor used by the panel. */
export type EntryMode = 'grid' | 'scan';
export type EntryCharset = 'text' | 'ssid' | 'password' | 'hostname' | 'number';
export type EntryOp = 'next' | 'previous' | 'select' | 'up' | 'down' | 'left' | 'right' | 'back' | 'backspace' | 'done' | 'text' | 'replace' | 'pick' | 'tick';
export type EntryOutcome = 'editing' | 'committed' | 'cancelled';
export type EntryKind = 'character' | 'space' | 'backspace' | 'done' | 'cancel' | 'shift' | 'page' | 'group' | 'back' | 'cursor_left' | 'cursor_right';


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
export interface EntryCell { readonly label: string; readonly box: EntryBox; readonly selected: boolean; readonly active: boolean; readonly kind: EntryKind }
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
interface EntryState {
 readonly draft: string; readonly mode: EntryMode; readonly outcome: EntryOutcome;
 readonly level: number; readonly group: number; readonly until: number;
 readonly cursor?: number; readonly shape?: number; readonly page?: number;
 readonly row?: number; readonly col?: number; readonly shift?: number; readonly item?: number;
}
interface EntryViewport { width: number; height: number; round: boolean }

/** A clone shares an immutable state until either copy takes a step. */
export class EntryModel {
 private state: EntryState;
 private viewport?: EntryViewport;
 readonly config: EntryConfig;

 constructor(config: EntryConfig) {
  this.config = { ...config, max_length: Math.min(config.max_length, BYTE_LIMIT) };
  const draft = valid_entry_text(config.initial, this.config.max_length, config.charset) ? config.initial : '';
  this.state = { draft, mode: config.mode, outcome: 'editing', level: 1, group: 0, until: 0 };
 }
 private request<T>(op: string, extra: Partial<EntryStep & EntryViewport & { preedit: string; mode: EntryMode }> = {}): T {
  const { title, charset, max_length, secret } = this.config;
  return entry_operation<T>({ title, charset, max_length, secret, ...this.state, op, ...extra });
 }
 clone(): EntryModel {
  const copy = new EntryModel(this.config);
  copy.state = this.state;
  copy.viewport = this.viewport;
  return copy;
 }
 get draft(): string { return this.state.draft; }
 get outcome(): EntryOutcome { return this.state.outcome; }
 get mode(): EntryMode { return this.state.mode; }
 get level(): number { return this.state.level; }
 reveal_active(now_ms: number): boolean { return this.config.secret && now_ms < this.state.until; }
 set_mode(mode: EntryMode): void { this.state = this.request('switch', { mode }); }
 set_viewport(viewport: EntryViewport): void {
  if (this.outcome !== 'editing') return;
  if (this.viewport?.width === viewport.width && this.viewport.height === viewport.height && this.viewport.round === viewport.round) return;
  this.state = this.request('viewport', viewport);
  this.viewport = { ...viewport };
 }
 apply(step: EntryStep): void {
  if (this.outcome !== 'editing' || step.op === 'tick') return;
  if (step.op === 'pick' && (!Number.isSafeInteger(step.index) || (step.index ?? -1) < 0)) return;
  // JSON erases malformed surrogate pairs before the engine can reject them.
  if (step.text && !valid_entry_text(step.text, this.config.max_length, this.config.charset)) return;
  this.state = this.request(step.op, step);
 }
 pick_index_for_cell(cell: number): number {
  if (this.mode !== 'scan' || this.level !== 1) return cell;
  const count = this.key_count();
  return (this.state.group + count + cell - 2) % count;
 }
 visible_draft(now_ms: number): string { return this.request('visible', { now_ms }); }
 key_count(): number { return this.request('count'); }
 focus_label(): string { return this.request('focus'); }
 focus_chars(): string { return this.request('chars'); }
 layout(width: number, height: number, round: boolean, now_ms: number, preedit = ''): EntryView {
  this.set_viewport({ width, height, round });
  return this.request('layout', { width, height, round, now_ms, preedit });
 }
}
