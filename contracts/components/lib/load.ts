/**
 * Discovers and parses registry source files. A file is either one entry (`kind:` at the top, named
 * `<kind>.yaml`) or a category file (`category:` plus `components: [entry, ...]`, named `<category>.yaml`).
 */
// External
import {basename, join, relative} from "node:path";
// Ours
import {parse_yaml} from "./yaml_io.ts";
import {CATEGORIES, type Issue, type JsonValue, type RegistryEntry, type SourcedEntry} from "./types.ts";

const is_object = (value: JsonValue | undefined): value is {readonly [key: string]: JsonValue} => typeof value === "object" && value !== null && !Array.isArray(value);
/** Directories under contracts/components excluded from the active registry. */
const SKIPPED_PREFIXES = ["archive/", "tests/", "lib/", "node_modules/"];

/** Result of loading: parsed (unvalidated) entries and problems found while reading. */
export interface LoadResult {readonly entries: readonly SourcedEntry[]; readonly issues: readonly Issue[]; readonly files: readonly string[]}

/** Turns one parsed file into entries; shape problems become issues. Exported for tests. */
export function entries_from_document(document: JsonValue, source: string, issues: Issue[]): SourcedEntry[] {
 const problem = (code: string, message: string): void => { issues.push({code, kind: "?", path: "/", message, source}); };
 if (!is_object(document)) { problem("file_shape", "a registry file must be a mapping"); return []; }
 const file_stem = basename(source).replace(/\.ya?ml$/u, "");
 if (Object.hasOwn(document, "components")) {
  const allowed = new Set(["category", "components"]);
  for (const key of Object.keys(document)) if (!allowed.has(key)) problem("file_shape", `a category file accepts only "category" and "components" at the top level, not "${key}"`);
  const category = document.category;
  if (typeof category !== "string" || !(CATEGORIES as readonly string[]).includes(category)) { problem("file_shape", `a category file needs "category" (one of ${CATEGORIES.join(", ")})`); return []; }
  if (file_stem !== category) problem("file_name", `a category file for "${category}" must be named ${category}.yaml, not ${basename(source)}`);
  const list = document.components;
  if (!Array.isArray(list)) { problem("file_shape", "`components` must be a list of entries"); return []; }
  const found: SourcedEntry[] = [];
  for (const item of list) {
   if (!is_object(item)) { problem("file_shape", "every item of `components` must be a mapping"); continue; }
   if (item.category !== undefined && item.category !== category) problem("file_shape", `entry "${String(item.kind)}" has category ${JSON.stringify(item.category)} inside the ${category} file`);
   found.push({entry: {category, ...item} as unknown as RegistryEntry, source});
  }
  return found;
 }
 if (typeof document.kind !== "string") { problem("file_shape", "a registry file needs `kind:` (single entry) or `components:` (category file)"); return []; }
 if (file_stem !== document.kind) problem("file_name", `a single-entry file must be named <kind>.yaml (found ${basename(source)} for kind "${document.kind}")`);
 return [{entry: document as unknown as RegistryEntry, source}];
}

/** Reads every `**\/*.yaml` under `directory` in sorted order. */
export async function load_registry_sources(directory: string): Promise<LoadResult> {
 const issues: Issue[] = [];
 const entries: SourcedEntry[] = [];
 const files: string[] = [];
 const found: string[] = [];
 for await (const path of new Bun.Glob("**/*.yaml").scan({cwd: directory, onlyFiles: true})) {
  if (SKIPPED_PREFIXES.some(prefix => path.startsWith(prefix))) continue;
  found.push(path);
 }
 found.sort();
 for (const path of found) {
  const absolute = join(directory, path);
  const source = relative(directory, absolute);
  files.push(source);
  let document: JsonValue;
  try { document = parse_yaml(await Bun.file(absolute).text()); }
  catch (error: unknown) { issues.push({code: "yaml_parse", kind: "?", path: "/", message: error instanceof Error ? error.message : String(error), source}); continue; }
  entries.push(...entries_from_document(document, source, issues));
 }
 return {entries, issues, files};
}
