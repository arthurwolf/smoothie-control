// External
import Dexie, { type Table } from 'dexie';
import type { ScreenParameterIdentity } from '@smoothie-control/core';
/**
 * One file of an interface folder, keyed by `(interface_id, path)` (plan decision A9). The browser mirrors the device's
 * plain `data/screens/src/<folder>/` tree: no revisions, manifests, hashes or activation pointers. `bytes` is always a
 * private copy; `updated_at` is the host clock in milliseconds at the last write.
 */
export interface ContentFileRecord { interface_id: string; path: string; bytes: Uint8Array; updated_at: number; edit_id?: string; }
/** Derived size of one interface, updated atomically with every content mutation. */
export interface ContentTotals {
 interface_id: string;
 files: number;
 bytes: number;
 /** Identity of the path set only. Missing on old summaries and after a full replacement. */
 names_id?: string;
}
export interface ScreenEditUndoRecord {
 interface_id: string;
 path: string;
 edit_id: string;
 prior: ContentFileRecord;
}
export interface ScreenOverrideRevision {
 identity: ScreenParameterIdentity;
 base: Uint8Array;
 bytes: Uint8Array;
 edit_id: string;
}
export interface ScreenOverrideRecord extends ScreenOverrideRevision {
 interface_id: string;
 path: string;
 tuple_sha256: string;
 prior?: ScreenOverrideRevision;
}
/** `version` is whatever was stored (older or newer builds); every reader validates it before use. */
export interface SettingRecord { key: string; version: number; value: string; }
export interface DiagnosticRecord { id?: number; component: string; operation: string; code: string; severity: 'info' | 'warning' | 'error'; message: string; now_ms: number; session_id?: number; request_id?: number; path?: string; count: number; last_ms: number; }
/** All persisted byte buffers are copies; no FileSystem/serial/plugin handles persist. */
export class BrowserDatabase extends Dexie {
 content_files!: Table<ContentFileRecord, [string, string]>; settings!: Table<SettingRecord, string>; diagnostics!: Table<DiagnosticRecord, number>;
 content_totals!: Table<ContentTotals, string>;
 screen_edit_undo!: Table<ScreenEditUndoRecord, [string, string]>;
 screen_overrides!: Table<ScreenOverrideRecord, [string, string, string]>;
 constructor(name: string, on_blocked: () => void) {
  super(name);
  // Version 1 is kept so Dexie can upgrade databases written before the revision store was removed.
  this.version(1).stores({ packages: 'package_id', revisions: 'revision,state', files: '[revision+path],revision', activations: 'slot', settings: 'key', diagnostics: '++id,now_ms' });
  // Version 2 drops every revision table (their rows are discarded, not converted: interfaces are imported again as
  // plain folders) and adds the plain file map. settings and diagnostics are inherited unchanged.
  this.version(2).stores({ packages: null, revisions: null, files: null, activations: null, content_files: '[interface_id+path],interface_id' });
  this.version(3).stores({ screen_edit_undo: '[interface_id+path],interface_id', screen_overrides: '[interface_id+path+tuple_sha256],[interface_id+path],interface_id' });
  // Add only the summary store. Older content and undo rows remain in place.
  this.version(4).stores({ content_totals: 'interface_id' });
  this.on('blocked', on_blocked); this.on('versionchange', () => { this.close(); on_blocked(); });
 }
}
