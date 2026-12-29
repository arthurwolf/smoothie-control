import { app } from 'electron';
import { mkdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { DEFAULT_SETTINGS, MAX_SCALE, MIN_SCALE, type DesktopSettings } from '../shared/ipc';

const clamp = (value: number, low: number, high: number): number => Math.min(high, Math.max(low, value));
const text = (value: unknown, fallback: string): string => typeof value === 'string' && value.length > 0 && value.length < 200 ? value : fallback;
const flag = (value: unknown, fallback: boolean): boolean => typeof value === 'boolean' ? value : fallback;
const rect = (value: unknown): DesktopSettings['settings_bounds'] => {
 const r = value as Record<string, unknown> | null;
 return r && [r.x, r.y, r.width, r.height].every(n => typeof n === 'number' && Number.isFinite(n)) ? { x: r.x as number, y: r.y as number, width: r.width as number, height: r.height as number } : null;
};

/** Validate any untrusted object (disk or renderer) into a complete settings record. */
export function sanitize(input: Partial<DesktopSettings>, base: DesktopSettings): DesktopSettings {
 const p = input as Record<string, unknown>;
 const position = p.position as { x?: unknown; y?: unknown } | null | undefined;
 return {
  version: 1,
  display_id: text(p.display_id, base.display_id),
  round_id: typeof p.round_id === 'string' && p.round_id.length < 200 ? p.round_id : base.round_id,
  show_floats: flag(p.show_floats, base.show_floats),
  interface_id: text(p.interface_id, base.interface_id),
  scale: typeof p.scale === 'number' && Number.isFinite(p.scale) ? clamp(p.scale, MIN_SCALE, MAX_SCALE) : base.scale,
  titlebar: flag(p.titlebar, base.titlebar),
  shadow: flag(p.shadow, base.shadow),
  always_on_top: flag(p.always_on_top, base.always_on_top),
  opacity: typeof p.opacity === 'number' && Number.isFinite(p.opacity) ? clamp(p.opacity, 0.3, 1) : base.opacity,
  remember_position: flag(p.remember_position, base.remember_position),
  position: p.position === null ? null : position && typeof position.x === 'number' && typeof position.y === 'number' ? { x: Math.round(position.x), y: Math.round(position.y) } : base.position,
  settings_bounds: p.settings_bounds === undefined ? base.settings_bounds : rect(p.settings_bounds),
  controls_bounds: p.controls_bounds === undefined ? base.controls_bounds : rect(p.controls_bounds),
  controls_on_top: flag(p.controls_on_top, base.controls_on_top),
  settings_section: text(p.settings_section, base.settings_section),
  serial_known: Array.isArray(p.serial_known) ? p.serial_known.filter((v): v is string => typeof v === 'string' && v.length < 300).slice(0, 32) : base.serial_known,
  auto_select_serial: flag(p.auto_select_serial, base.auto_select_serial),
 };
}

/** JSON settings file with debounced atomic writes and change listeners. */
export class SettingsStore {
 private data: DesktopSettings = { ...DEFAULT_SETTINGS };
 private saved?: string;
 private readonly file = join(app.getPath('userData'), 'desktop-settings.json');
 private timer: ReturnType<typeof setTimeout> | undefined;
 private readonly listeners = new Set<(settings: DesktopSettings, previous: DesktopSettings) => void>();

 constructor() {
  try {
   const stored = JSON.parse(readFileSync(this.file, 'utf8')) as Partial<DesktopSettings>;
   this.data = sanitize(stored, DEFAULT_SETTINGS);
   this.saved = JSON.stringify(stored, null, 1);
  } catch { /* first run or unreadable file: defaults */ }
 }
 get(): DesktopSettings { return this.data; }
 set(patch: Partial<DesktopSettings>): DesktopSettings {
  const previous = this.data;
  this.data = sanitize(patch, previous);
  if (JSON.stringify(previous) === JSON.stringify(this.data)) return this.data;
  for (const listener of this.listeners) listener(this.data, previous);
  this.schedule();
  return this.data;
 }
 reset(): DesktopSettings { return this.set({ ...DEFAULT_SETTINGS, serial_known: this.data.serial_known }); }
 onChange(listener: (settings: DesktopSettings, previous: DesktopSettings) => void): void { this.listeners.add(listener); }
 flush(): void {
  if (this.timer) clearTimeout(this.timer);
  this.timer = undefined;
  try {
   const next = JSON.stringify(this.data, null, 1);
   if (next === this.saved) return;
   mkdirSync(app.getPath('userData'), { recursive: true });
   const temp = `${this.file}.tmp`;
   writeFileSync(temp, next);
   renameSync(temp, this.file);
   this.saved = next;
  } catch (error) { console.error('Could not save desktop settings', error); }
 }
 private schedule(): void { if (this.timer) clearTimeout(this.timer); this.timer = setTimeout(() => this.flush(), 400); }
}
