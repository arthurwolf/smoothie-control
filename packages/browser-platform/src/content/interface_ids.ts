// Interfaces as plain folders (docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.1-§3.2). This module mirrors
// firmware/components/sc_platform/include/sc_platform/interface_catalogue.hpp: the same folder grammar, id format,
// shared-path mapping and boot order. It is pure (no I/O) so the browser and the firmware rules can be compared directly.
// External
import { normalize_content_path } from '@smoothie-control/core';

/**
 * Content roots. `sd`, `flash` and `builtin` are the firmware roots. `browser` is browser-only: interfaces imported
 * from a picked folder, file list or URL that exist only in this browser's IndexedDB.
 */
export const INTERFACE_ROOTS = ['sd', 'flash', 'builtin', 'browser'] as const;
export type InterfaceRoot = typeof INTERFACE_ROOTS[number];
/** Source tree of every root (plan §3.1); `shared/` is the reserved library folder. */
export const SOURCE_PREFIX = 'data/screens/src/';
export const SHARED_FOLDER = 'shared';
/** Device library files are common; machine task files belong to their declared consumers. */
export function shared_package_path(path: string, required: ReadonlySet<string>): boolean {
 return !path.startsWith(`${SHARED_FOLDER}/machine-v1/`) || required.has(path);
}
export const BUILTIN_INTERFACE_ID = 'builtin:demo';
/** At most this many interfaces are listed per catalogue (firmware `InterfaceCatalogue::kMaxInterfaces`). */
export const MAX_INTERFACES = 64;

export interface ParsedInterfaceId { readonly root: InterfaceRoot; readonly folder: string; }
/** One catalogue entry as the boot-order rule sees it. */
export interface InterfaceChoice { readonly interface_id: string; readonly root: InterfaceRoot; readonly valid: boolean; }

/** Folder grammar = interface id grammar of `decode_interface_metadata`: `[a-z][a-z0-9_-]{0,47}`. */
export function valid_interface_folder(folder: string): boolean {
 return /^[a-z][a-z0-9_-]{0,47}$/u.test(folder);
}

/** `"<root>:<folder>"`, e.g. `sd:cnc`. */
export function interface_id_for(root: InterfaceRoot, folder: string): string {
 return `${root}:${folder}`;
}

/** `"sd:cnc"` -> `{root:'sd', folder:'cnc'}`; undefined for an unknown root or an invalid folder. */
export function parse_interface_id(id: string): ParsedInterfaceId | undefined {
 const colon = id.indexOf(':');
 if (colon < 0) return undefined;
 const root = id.slice(0, colon);
 const folder = id.slice(colon + 1);
 if (!valid_interface_folder(folder)) return undefined;
 const known = INTERFACE_ROOTS.find(candidate => candidate === root);
 return known ? { root: known, folder } : undefined;
}

/**
 * Where a file of an interface lives below its root: `shared/<rest>` -> `data/screens/src/shared/<rest>`, any other
 * path -> `data/screens/src/<folder>/<path>`. Undefined for a builtin or invalid id and for an invalid path.
 */
export function interface_content_path(interface_id: string, path: string): string | undefined {
 const parsed = parse_interface_id(interface_id);
 if (!parsed || parsed.root === 'builtin') return undefined;
 const normalized = normalize_content_path(path);
 if (!normalized.ok || normalized.value !== path) return undefined;
 const shared = `${SHARED_FOLDER}/`;
 if (path.startsWith(shared)) return path.length === shared.length ? undefined : SOURCE_PREFIX + path;
 return `${SOURCE_PREFIX}${parsed.folder}/${path}`;
}

/** Names the catalogue skips: the shared library, hidden/in-progress folders (`.incoming-*`, `.trash-*`). */
export function is_catalogue_folder(name: string): boolean {
 return name !== '' && !name.startsWith('.') && name !== SHARED_FOLDER;
}

/**
 * Boot order (firmware `choose_interface`): the stored id when it names a valid entry, else the first valid SD
 * interface by folder name, else the first valid flash interface, else `builtin:demo`.
 */
export function choose_interface(entries: readonly InterfaceChoice[], stored: string | undefined): string {
 if (stored && entries.some(entry => entry.valid && entry.interface_id === stored)) return stored;
 if (stored === BUILTIN_INTERFACE_ID) return BUILTIN_INTERFACE_ID;
 for (const root of ['sd', 'flash'] as const) {
  const first = entries.find(entry => entry.valid && entry.root === root);
  if (first) return first.interface_id;
 }
 return BUILTIN_INTERFACE_ID;
}

/**
 * Stable `browser:<folder>` id for an imported package that has no folder of its own: the package id lowercased, with
 * every character outside the folder grammar replaced by `-`, truncated to 48 characters and prefixed when it does not
 * start with a letter. Re-importing the same package therefore replaces the same folder.
 */
export function browser_interface_id(package_id: string): string {
 let folder = package_id.toLowerCase().replace(/[^a-z0-9_-]/gu, '-');
 if (!/^[a-z]/u.test(folder)) folder = `p-${folder}`;
 return interface_id_for('browser', folder.slice(0, 48));
}
