/**
 * The pure build pipeline: registry sources in, generated files and issues out. No file access, so tests can
 * drive it with in-memory inputs; build.ts adds the file system around it.
 */
// Ours
import {documentation_files, update_navigation} from "./emit_docs.ts";
import {emit_binary_registry, emit_cpp_include, emit_typescript} from "./emit_native.ts";
import {generate_screen_schema, primitive_fields_from_schema, schema_text} from "./emit_schema.ts";
import {validate_against_ref} from "./json_schema.ts";
import {build_bundle, bundle_json} from "./model.ts";
import {validate_entries} from "./validate.ts";
import type {Issue, RegistryEntry, SourcedEntry} from "./types.ts";

type Obj = {[key: string]: unknown};

/** A generated text file; `path` is relative to the repository root. */
export interface TextOutputFile {readonly path: string; readonly text: string}
/** A generated binary file; `path` is relative to the repository root. */
export interface BinaryOutputFile {readonly path: string; readonly bytes: Uint8Array}
export type OutputFile = TextOutputFile | BinaryOutputFile;

/** True for a text output (narrowing helper). */
export function is_text_output(file: OutputFile): file is TextOutputFile { return "text" in file; }

export const OUTPUT_PATHS = Object.freeze({
 registry: "contracts/components/registry.json",
 typescript: "packages/contracts/src/component_registry.ts",
 cpp: "contracts/native/include/smoothie_control/component_registry.inc",
 cpp_binary: "contracts/native/include/smoothie_control/component_registry.bin.inc",
 binary_registry: "contracts/components/out/component-registry.screg",
 screen_schema: "contracts/schema/screen.schema.json",
 manual_schema: "docs/ui-manual/assets/schemas/screen.schema.json",
 navigation: "docs/ui-manual/_data/navigation.yml",
 pages_directory: "docs/ui-manual/pages/components",
});

export interface PipelineInput {
 readonly sourced: readonly SourcedEntry[];
 readonly load_issues: readonly Issue[];
 readonly entry_schema: Obj;
 /** Current contracts/schema/screen.schema.json (generated definitions are replaced). */
 readonly screen_schema: Obj;
 /** Current docs/ui-manual/_data/navigation.yml. */
 readonly navigation_text: string;
 /** True when packages/contracts/src/components.ts exports `ComponentRegistry`. */
 readonly typed_import: boolean;
}

export interface PipelineResult {
 readonly issues: readonly Issue[];
 readonly files: readonly OutputFile[];
 readonly kinds: readonly string[];
 readonly sha256: string | undefined;
 /** SHA-256 of the binary registry (component-registry.screg); undefined when nothing was generated. */
 readonly binary_sha256?: string;
}

/** Validates the example nodes of every entry against the generated screen schema. */
export function check_examples(entries: ReadonlyMap<string, RegistryEntry>, screen_schema: Obj, sources: ReadonlyMap<string, string>): Issue[] {
 const issues: Issue[] = [];
 for (const entry of entries.values()) {
  for (const name of ["minimal", "complete"] as const) {
   const node = entry.example[name] as unknown as {readonly kind?: unknown};
   const path = `/example/${name}`;
   if (node.kind !== entry.kind) issues.push({code: "example_kind", kind: entry.kind, path: `${path}/kind`, message: `the ${name} example must be a ${entry.kind} node`, source: sources.get(entry.kind)});
   for (const issue of validate_against_ref(screen_schema, "#/$defs/node", node)) issues.push({code: "example_schema", kind: entry.kind, path: `${path}${issue.path}`, message: issue.message, source: sources.get(entry.kind)});
  }
 }
 return issues;
}

export function run_pipeline(input: PipelineInput): PipelineResult {
 const issues: Issue[] = [...input.load_issues];
 const primitive_fields = primitive_fields_from_schema(input.screen_schema);
 const checked = validate_entries(input.sourced, {entry_schema: input.entry_schema, primitive_fields});
 issues.push(...checked.issues);
 const entries = checked.valid_entries;
 const sources = new Map<string, string>(input.sourced.map(item => [item.entry.kind, item.source]));
 const bundle = build_bundle(entries);
 const screen_schema = generate_screen_schema(input.screen_schema, bundle);
 if (issues.length === 0) issues.push(...check_examples(entries, screen_schema, sources));
 const native = emit_cpp_include(bundle);
 issues.push(...native.issues);
 if (issues.length > 0) return {issues, files: [], kinds: bundle.kinds, sha256: bundle.sha256};
 const binary = emit_binary_registry(bundle);
 const schema_json = schema_text(screen_schema);
 const docs = documentation_files(entries, sources);
 const files: OutputFile[] = [
  {path: OUTPUT_PATHS.registry, text: bundle_json(bundle)},
  {path: OUTPUT_PATHS.typescript, text: emit_typescript(bundle, {typed_import: input.typed_import})},
  {path: OUTPUT_PATHS.cpp, text: native.text},
  {path: OUTPUT_PATHS.cpp_binary, text: binary.include_text},
  {path: OUTPUT_PATHS.binary_registry, bytes: binary.bytes},
  {path: OUTPUT_PATHS.screen_schema, text: schema_json},
  {path: OUTPUT_PATHS.manual_schema, text: schema_json},
  ...docs.map(file => ({path: `docs/ui-manual/${file.path}`, text: file.text})),
  {path: OUTPUT_PATHS.navigation, text: update_navigation(input.navigation_text, [...entries.values()].sort((left, right) => left.kind.localeCompare(right.kind)))},
 ];
 return {issues, files, kinds: bundle.kinds, sha256: bundle.sha256, binary_sha256: binary.sha256};
}

