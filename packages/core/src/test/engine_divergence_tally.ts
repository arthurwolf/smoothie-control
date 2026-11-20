// Diagnostic: tallies engine-vs-TypeScript divergences by category (not a test). Run: bun src/test/engine_divergence_tally.ts
import { isDeepStrictEqual } from "node:util";
import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type JsonValue } from "@smoothie-control/contracts";
import * as ts from "../index.ts";
import * as ec from "../engine/content_operations.ts";
import * as es from "../engine/screen_operations.ts";
import { PATH_SAMPLES, corpus_files, mutations } from "./engine_differential_corpus.ts";
type R = { ok: boolean; value?: unknown; error?: { code: string; message: string } & Record<string, unknown> };
const tally = new Map<string, { count: number; example: string }>();
function compare(op: string, label: string, a: R, b: R): void {
    a = structuredClone(a); b = structuredClone(b);
    if (isDeepStrictEqual(a, b)) return add(`${op}: equal`, "");
    let category: string;
    if (a.ok !== b.ok) category = `ok differs (engine ${a.ok})`;
    else if (a.ok) category = "success shape";
    else if (a.error!.code !== b.error!.code) category = `code ${b.error!.code} -> ${a.error!.code}`;
    else if (a.error!.message !== b.error!.message) category = "message wording";
    else category = "error fields";
    let detail = label;
    if (category === "success shape" || category === "error fields") detail += " " + first_difference(a.ok ? a.value : a.error, b.ok ? b.value : b.error, "");
    add(`${op}: ${category}`, detail);
}
function first_difference(a: unknown, b: unknown, at: string): string {
    if (isDeepStrictEqual(a, b)) return "";
    if (typeof a === "object" && a && typeof b === "object" && b) {
        for (const key of new Set([...Object.keys(a), ...Object.keys(b)])) {
            const d = first_difference((a as never)[key], (b as never)[key], `${at}/${key}`);
            if (d) return d;
        }
    }
    return `${at}: engine ${JSON.stringify(a)?.slice(0, 160)} ts ${JSON.stringify(b)?.slice(0, 160)}`;
}
function add(key: string, example: string): void {
    const item = tally.get(key) ?? { count: 0, example };
    item.count++;
    tally.set(key, item);
}
const files = corpus_files();
for (const path of [...PATH_SAMPLES, ...files.map(f => f.path)]) compare("path", JSON.stringify(path), ec.normalize_content_path(path) as R, ts.normalize_content_path(path) as R);
for (const f of files) for (const [i, bytes] of [f.bytes, ...mutations(f.bytes)].entries()) {
    compare("yaml", `${f.path}#${i}`, ec.read_restricted_yaml(bytes, DEFAULT_LIMITS, f.path) as R, ts.read_restricted_yaml(bytes, DEFAULT_LIMITS, f.path) as R);
    if (f.path.endsWith("package.yaml")) compare("package", `${f.path}#${i}`, ec.decode_package_metadata(bytes, DEFAULT_LIMITS) as R, ts.decode_package_metadata(bytes, DEFAULT_LIMITS) as R);
    if (f.path.endsWith("interface.yaml")) for (const folder of [f.folder, "other", "Bad", ""])
        compare("interface", `${f.path}#${i}:${folder}`, ec.decode_interface_metadata(bytes, folder, DEFAULT_LIMITS) as R, ts.decode_interface_metadata(bytes, folder, DEFAULT_LIMITS) as R);
    if (!/(^|\/)(package|interface)\.yaml$/.test(f.path) && !f.path.startsWith("themes/")) for (const options of [{}, { registry: COMPONENT_REGISTRY }]) {
        const tag = options.registry ? "screen+lib" : "screen";
        compare(tag, `${f.path}#${i}`, es.decode_screen(bytes, DEFAULT_LIMITS, f.path, options) as R, ts.decode_screen(bytes, DEFAULT_LIMITS, f.path, options) as R);
    }
}
for (const [key, { count, example }] of [...tally].sort()) console.log(`${String(count).padStart(6)}  ${key}${example ? `   e.g. ${example}` : ""}`);
