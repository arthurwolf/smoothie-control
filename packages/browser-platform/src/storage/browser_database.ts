// External
import Dexie, { type Table } from 'dexie';
// Ours
import type { ActivationPlan } from '@smoothie-control/contracts';
export interface PackageRecord { package_id: string; selected_revision: string; }
export interface RevisionRecord { revision: string; state: 'staging' | 'ready' | 'active'; manifest_bytes: Uint8Array; plan?: ActivationPlan; }
export interface FileRecord { revision: string; path: string; sha256: string; bytes: Uint8Array; }
export interface ActivationRecord { slot: 'current'; revision: string; previous_revision?: string; generation: number; }
export interface SettingRecord { key: string; version: 1; value: string; }
export interface DiagnosticRecord { id?: number; component: string; operation: string; code: string; severity: 'info' | 'warning' | 'error'; message: string; now_ms: number; session_id?: number; request_id?: number; path?: string; count: number; last_ms: number; }
/** All persisted byte buffers are copies; no FileSystem/serial/plugin handles persist. */
export class BrowserDatabase extends Dexie {
 packages!: Table<PackageRecord, string>; revisions!: Table<RevisionRecord, string>; files!: Table<FileRecord, [string, string]>;
 activations!: Table<ActivationRecord, string>; settings!: Table<SettingRecord, string>; diagnostics!: Table<DiagnosticRecord, number>;
 constructor(name: string, on_blocked: () => void) {
  super(name); this.version(1).stores({ packages: 'package_id', revisions: 'revision,state', files: '[revision+path],revision', activations: 'slot', settings: 'key', diagnostics: '++id,now_ms' });
  this.on('blocked', on_blocked); this.on('versionchange', () => { this.close(); on_blocked(); });
 }
}
