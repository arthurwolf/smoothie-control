import type { Result } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import type { BrowserDatabase } from './browser_database';
/** Every theme a browser or desktop host can pick; the theme files live in `themes/<id>.yaml`. */
export const BROWSER_THEME_IDS = ['light', 'material-dark', 'cyberpunk-dark', 'blueprint-dark', 'retro', 'roobot', 'roobot-dark', 'botify', 'verre', 'vector-defense'] as const;
export type BrowserThemeId = typeof BROWSER_THEME_IDS[number];
export interface BrowserSettings { theme: BrowserThemeId; density: number; sound: boolean; volume: number; selected_interface_id?: string; }
export const DEFAULT_SETTINGS: BrowserSettings = { theme: 'material-dark', density: 1, sound: false, volume: 0.3 };
/** Whitelist settings into a plain versioned record before persistence. */
export function serialize_settings(value: BrowserSettings): string { return JSON.stringify({ theme: value.theme, density: value.density, sound: value.sound, volume: value.volume, selected_interface_id: value.selected_interface_id }); }
/** Storage owns defaults, validation and writes; shell state never acts as a receipt. */
export class SettingsRepository {
 constructor(private readonly database: BrowserDatabase) {}
 async read(): Promise<Result<BrowserSettings>> {
  try {
   const record = await this.database.settings.get('appearance.v1'); if (!record) return success({ ...DEFAULT_SETTINGS });if(record.version!==1)return failure('settings_version','Saved appearance settings use an unsupported version.',false);
   const parsed: unknown = JSON.parse(record.value);
   if (!parsed || typeof parsed !== 'object') return failure('invalid_settings', 'Saved settings are invalid.');
   const value = parsed as Record<string, unknown>;
   if (!(BROWSER_THEME_IDS as readonly string[]).includes(String(value.theme)) || typeof value.density !== 'number' || !Number.isFinite(value.density) || value.density < 0.5 || value.density > 2 || typeof value.sound !== 'boolean' || typeof value.volume !== 'number' || !Number.isFinite(value.volume) || value.volume < 0 || value.volume > 1) return failure('invalid_settings', 'Saved display settings require resetting.');
   return success({ theme: value.theme as BrowserSettings['theme'], density: value.density, sound: value.sound, volume: value.volume, ...(typeof value.selected_interface_id === 'string' ? { selected_interface_id: value.selected_interface_id } : {}) });
  } catch (error) { return { ok: false, error: boundary_error(error, 'Read display settings') }; }
 }
 async write(value: BrowserSettings): Promise<Result<void>> {
  try { await this.database.settings.put({ key: 'appearance.v1', version: 1, value: serialize_settings(value) }); return success(undefined); }
  catch (error) { return { ok: false, error: boundary_error(error, 'Save display settings') }; }
 }
}
