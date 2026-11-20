/**
 * YAML input and output of the registry tooling.
 *
 * Input uses Bun's built-in YAML parser (the repository's restricted reader lives in packages/core and
 * imports the workspace package `@smoothie-control/contracts`, which does not resolve without an install).
 * Bun's parser silently accepts duplicate keys, anchors and tags, so `lint_restricted_yaml` rejects those
 * first: registry files stay inside the restricted subset the cores' own reader accepts.
 *
 * Output (`emit_yaml`) writes that same restricted subset, used for the example blocks in the manual.
 */
// Ours
import {assert_json_value} from "./json_schema.ts";
import type {JsonValue} from "./types.ts";

/** Problems that make a registry file unacceptable even though Bun parses it. */
export function lint_restricted_yaml(text: string): string[] {
 const problems: string[] = [];
 const stack: {indent: number; keys: Set<string>}[] = [];
 const lines = text.split("\n");
 let block_indent = -1;
 lines.forEach((raw, index) => {
  const line_number = index + 1;
  if (/^[ ]*\t/u.test(raw)) problems.push(`line ${line_number}: tab in indentation`);
  if (raw.includes("\r")) problems.push(`line ${line_number}: carriage return`);
  const indent = raw.length - raw.trimStart().length;
  if (block_indent >= 0) {
   if (raw.trim() === "" || indent > block_indent) return;
   block_indent = -1;
  }
  const body = raw.trim();
  if (body === "" || body.startsWith("#")) return;
  const bare = body.replace(/^(?:-\s+)+/u, "");
  // Quoted scalars may contain ` : !(`; only unquoted text can start an anchor, alias or tag.
  const unquoted = bare.replace(/"(?:[^"\\]|\\.)*"|'(?:[^']|'')*'/gu, '""');
  if (/^(?:&|\*|!)/u.test(unquoted) || /:\s+(?:&|\*|!)[^\s]/u.test(unquoted) || /^<<:/u.test(bare)) problems.push(`line ${line_number}: anchors, aliases, tags and merge keys are not allowed`);
  if (body === "---" || body === "...") problems.push(`line ${line_number}: document markers are not allowed`);
  const dashes = /^((?:-\s+)*)/u.exec(body)?.[1] ?? "";
  const key_match = /^(?:"((?:[^"\\]|\\.)*)"|'((?:[^']|'')*)'|([^\s#'"\[\]{},&*!|>][^:#]*?))\s*:(?:\s|$)/u.exec(body.slice(dashes.length));
  if (/\|[+-]?\s*$|>[+-]?\s*$/u.test(body)) block_indent = indent;
  if (!key_match) return;
  const key = key_match[1] ?? key_match[2] ?? key_match[3] ?? "";
  const key_indent = indent + dashes.length;
  if (dashes.length > 0) { while (stack.length > 0 && (stack[stack.length - 1]?.indent ?? 0) >= key_indent) stack.pop(); stack.push({indent: key_indent, keys: new Set()}); }
  else while (stack.length > 0 && (stack[stack.length - 1]?.indent ?? 0) > key_indent) stack.pop();
  let frame = stack[stack.length - 1];
  if (!frame || frame.indent !== key_indent) { frame = {indent: key_indent, keys: new Set()}; stack.push(frame); }
  if (frame.keys.has(key)) problems.push(`line ${line_number}: duplicate key "${key}"`);
  frame.keys.add(key);
 });
 return problems;
}

/** Parses YAML text into plain JSON values; throws with a readable message on failure. */
export function parse_yaml(text: string): JsonValue {
 const problems = lint_restricted_yaml(text);
 if (problems.length > 0) throw new Error(problems.slice(0, 3).join("; "));
 return assert_json_value(Bun.YAML.parse(text));
}

const RESERVED_WORDS = new Set(["true", "false", "null", "yes", "no", "on", "off", "~"]);
function scalar_text(value: string | number | boolean | null): string {
 if (value === null) return "null";
 if (typeof value === "number" || typeof value === "boolean") return String(value);
 if (value === "" || RESERVED_WORDS.has(value.toLowerCase())) return JSON.stringify(value);
 if (/^[-+]?[0-9.]/u.test(value) || /^\d{4}-\d\d-\d\d/u.test(value)) return JSON.stringify(value);
 if (/^[A-Za-z_][A-Za-z0-9_ ./+()%$-]*$/u.test(value) && !/\s$/u.test(value) && !value.includes(" #") && !value.includes(": ")) return value;
 return JSON.stringify(value);
}
const is_scalar = (value: JsonValue): value is string | number | boolean | null => value === null || typeof value !== "object";
const key_text = (key: string): string => (/^[A-Za-z_][A-Za-z0-9_]*$/u.test(key) ? key : JSON.stringify(key));

const FOLD_THRESHOLD = 80; // strings longer than this many characters are written as folded blocks
const FOLD_WIDTH = 80; // wrapped text, including indentation, stays within this many columns
const MINIMUM_TEXT_WIDTH = 40;
const NON_PRINTABLE = /[\u0000-\u001f\u007f-\u00a0\u2028\u2029]/u;

/** True when a string is long enough to fold and survives `>-` folding exactly (mirrors `can_fold` in examples/yaml_scalars.py). */
function can_fold(text: string): boolean {
 return Array.from(text).length > FOLD_THRESHOLD && text.includes(" ") && text === text.replace(/^ +| +$/gu, "") && !text.includes("  ") && !NON_PRINTABLE.test(text);
}

/** Greedy word wrap of a foldable string; joining the rows with single spaces restores the original. */
function fold_rows(text: string, indent: number): string[] {
 const width = Math.max(MINIMUM_TEXT_WIDTH, FOLD_WIDTH - indent);
 const rows: string[] = [];
 let row = "";
 for (const word of text.split(" ")) {
  if (row !== "" && Array.from(row).length + 1 + Array.from(word).length > width) { rows.push(row); row = word; } else row = row === "" ? word : `${row} ${word}`;
 }
 rows.push(row);
 return rows;
}

function flow_text(value: JsonValue): string | undefined {
 if (is_scalar(value)) return typeof value === "string" && (value.includes("\n") || can_fold(value)) ? undefined : scalar_text(value);
 if (Array.isArray(value)) {
  const items = value.map(item => flow_text(item as JsonValue));
  return items.some(item => item === undefined) ? undefined : `[${items.join(", ")}]`;
 }
 const entries = Object.entries(value as {readonly [key: string]: JsonValue}).map(([key, item]) => [key, flow_text(item)] as const);
 return entries.some(([, item]) => item === undefined) ? undefined : `{${entries.map(([key, item]) => `${key_text(key)}: ${item}`).join(", ")}}`;
}

function inline_candidate(value: JsonValue, width: number): string | undefined {
 if (is_scalar(value)) return typeof value === "string" && (value.includes("\n") || can_fold(value)) ? undefined : scalar_text(value);
 const flat = flow_text(value);
 if (flat === undefined || flat.length > width) return undefined;
 // Flow style only for shallow leaves: scalars, scalar lists and scalar-only mappings.
 const shallow = Array.isArray(value) ? (value as readonly JsonValue[]).every(is_scalar) : Object.values(value as {readonly [key: string]: JsonValue}).every(is_scalar);
 return shallow || flat.length <= 48 ? flat : undefined;
}

function emit_block(value: JsonValue, indent: number, lines: string[]): void {
 const pad = " ".repeat(indent);
 if (Array.isArray(value)) {
  for (const item of value as readonly JsonValue[]) {
   const inline = inline_candidate(item, 76 - indent);
   if (inline !== undefined) { lines.push(`${pad}- ${inline}`); continue; }
   if (typeof item === "string") { emit_text_block(`${pad}- `, item, indent + 2, lines); continue; }
   const nested: string[] = [];
   emit_block(item, indent + 2, nested);
   const first = nested[0] ?? "";
   lines.push(`${pad}- ${first.slice(indent + 2)}`, ...nested.slice(1));
  }
  return;
 }
 for (const [key, item] of Object.entries(value as {readonly [key: string]: JsonValue})) {
  const inline = inline_candidate(item, 76 - indent - key.length);
  if (inline !== undefined) { lines.push(`${pad}${key_text(key)}: ${inline}`); continue; }
  if (typeof item === "string") { emit_text_block(`${pad}${key_text(key)}: `, item, indent + 2, lines); continue; }
  lines.push(`${pad}${key_text(key)}:`);
  emit_block(item, indent + 2, lines);
 }
}

function emit_text_block(prefix: string, text: string, indent: number, lines: string[]): void {
 if (can_fold(text)) {
  lines.push(`${prefix}>-`);
  for (const row of fold_rows(text, indent)) lines.push(`${" ".repeat(indent)}${row}`);
  return;
 }
 const body = text.replace(/\n+$/u, "");
 const chomp = text.endsWith("\n") ? "" : "-";
 lines.push(`${prefix}|${chomp}`);
 for (const row of body.split("\n")) lines.push(row === "" ? "" : `${" ".repeat(indent)}${row}`);
}

/** Writes a JSON value as restricted YAML (block style with short leaves in flow style). */
export function emit_yaml(value: JsonValue): string {
 if (is_scalar(value)) return `${scalar_text(value)}\n`;
 const lines: string[] = [];
 emit_block(value, 0, lines);
 return `${lines.join("\n")}\n`;
}
