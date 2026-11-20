// External
import { readdirSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

/** Authoring sources and notes that live beside interface content but are never copied to SD. */
const AUTHORING = /(^|\/)(source\/|README\.md$|[^/]*\.(py|md|txt|json)$)/;

function walk(directory: string, prefix: string, out: string[]): void {
 for (const entry of readdirSync(directory, { withFileTypes: true })) {
  if (entry.name.startsWith('.')) continue;
  const relative = prefix + entry.name;
  if (entry.isDirectory()) walk(`${directory}/${entry.name}`, `${relative}/`, out); else out.push(relative);
 }
}

/**
 * Plain-folder inventory of one interface as the SD scan sees it (plan A9: package.yaml has no `files:` list): every
 * content file of the folder, plus the shared library under `shared/<rest>`. Authoring scripts and notes are excluded.
 */
export async function folder_inventory(folder: URL, shared?: URL): Promise<Map<string, Uint8Array>> {
 const files = new Map<string, Uint8Array>();
 const add = async (root: URL, prefix: string) => {
  const paths: string[] = []; walk(fileURLToPath(root), '', paths);
  for (const path of paths.sort()) if (!AUTHORING.test(path)) files.set(prefix + path, new Uint8Array(await Bun.file(new URL(path, root)).arrayBuffer()));
 };
 await add(folder, '');
 if (shared) await add(shared, 'shared/');
 return files;
}
