/** Shared fixtures of the registry tooling tests: the real seed registry plus helpers to mutate it. */
// External
import {join, resolve} from "node:path";
// Ours
import {load_registry_sources} from "../lib/load.ts";
import {assert_json_value} from "../lib/json_schema.ts";
import {run_pipeline, type PipelineResult} from "../lib/pipeline.ts";
import type {Issue, RegistryEntry, SourcedEntry} from "../lib/types.ts";

export const COMPONENTS_DIRECTORY = resolve(import.meta.dir, "..");
export const REPOSITORY_ROOT = resolve(COMPONENTS_DIRECTORY, "..", "..");
type Obj = {[key: string]: unknown};

async function read_object(path: string): Promise<Obj> { return assert_json_value(JSON.parse(await Bun.file(path).text())) as unknown as Obj; }

export const ENTRY_SCHEMA = await read_object(join(COMPONENTS_DIRECTORY, "registry.schema.json"));
export const SCREEN_SCHEMA = await read_object(join(REPOSITORY_ROOT, "contracts/schema/screen.schema.json"));
export const NAVIGATION_TEXT = await Bun.file(join(REPOSITORY_ROOT, "docs/ui-manual/_data/navigation.yml")).text();
const LOADED = await load_registry_sources(COMPONENTS_DIRECTORY);

/** A deep copy of the seed entries, so tests can mutate them freely. */
export function seed_entries(): SourcedEntry[] { return structuredClone([...LOADED.entries]) as SourcedEntry[]; }
export const SEED_LOAD_ISSUES: readonly Issue[] = LOADED.issues;

/** Runs the whole pipeline over `entries` with the real schemas. */
export function run(entries: readonly SourcedEntry[], load_issues: readonly Issue[] = []): PipelineResult {
 return run_pipeline({sourced: entries, load_issues, entry_schema: ENTRY_SCHEMA, screen_schema: SCREEN_SCHEMA, navigation_text: NAVIGATION_TEXT, typed_import: true});
}

/** Pipeline result after applying `mutate` to the seed entry of `kind` (a plain object edit). */
export function run_mutated(kind: string, mutate: (entry: Record<string, any>) => void): PipelineResult { // eslint-disable-line @typescript-eslint/no-explicit-any
 const entries = seed_entries();
 const target = entries.find(item => item.entry.kind === kind);
 if (!target) throw new Error(`no seed entry ${kind}`);
 mutate(target.entry as unknown as Record<string, any>); // eslint-disable-line @typescript-eslint/no-explicit-any
 return run(entries);
}

export const codes = (result: PipelineResult): string[] => result.issues.map(issue => issue.code);
export function entry_of(kind: string): RegistryEntry {
 const found = LOADED.entries.find(item => item.entry.kind === kind);
 if (!found) throw new Error(`no seed entry ${kind}`);
 return structuredClone(found.entry);
}
