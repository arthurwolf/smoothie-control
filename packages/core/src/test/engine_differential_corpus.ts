// External
import { readdirSync, readFileSync, statSync } from "node:fs";
import { basename, dirname, join, relative, resolve } from "node:path";

/** Repository root (packages/core/src/test -> ../../../..). */
export const REPOSITORY_ROOT = resolve(import.meta.dir, "..", "..", "..", "..");
const CORPUS_ROOTS = ["demos", "examples", "themes"];

/** One authored YAML file of the repository corpus. */
export interface CorpusFile {
    readonly path: string;
    readonly folder: string;
    readonly bytes: Uint8Array;
}

/** Every *.yaml file under demos/, examples/ and themes/, sorted by repository path. */
export function corpus_files(): readonly CorpusFile[] {
    const found: CorpusFile[] = [];
    const visit = (directory: string): void => {
        for (const name of readdirSync(directory).sort()) {
            const full = join(directory, name);
            if (statSync(full).isDirectory()) { visit(full); continue; }
            if (!name.endsWith(".yaml")) continue;
            found.push({ path: relative(REPOSITORY_ROOT, full), folder: basename(dirname(full)), bytes: new Uint8Array(readFileSync(full)) });
        }
    };
    for (const root of CORPUS_ROOTS) visit(join(REPOSITORY_ROOT, root));
    return found;
}

/**
 * Deterministic damaged variants of an input, so error paths (codes, messages, locations) are compared too:
 * truncations, an invalid UTF-8 byte, a tab indent, a duplicated first line and an empty document.
 */
export function mutations(bytes: Uint8Array): readonly Uint8Array[] {
    const out: Uint8Array[] = [new Uint8Array()];
    for (const fraction of [0.25, 0.5, 0.9]) out.push(bytes.slice(0, Math.floor(bytes.length * fraction)));
    const invalid = bytes.slice();
    if (invalid.length > 0) invalid[Math.floor(invalid.length / 2)] = 0xFF;
    out.push(invalid);
    const text = new TextDecoder().decode(bytes);
    const first_line = text.split("\n")[0] ?? "";
    out.push(new TextEncoder().encode(`${first_line}\n${text}`));
    out.push(new TextEncoder().encode(text.replace("\n  ", "\n\t")));
    return out;
}

/** Content paths that exercise the normalization grammar's accept and reject branches. */
export const PATH_SAMPLES: readonly string[] = [
    "", "a", "a.yaml", "a/b.yaml", "/abs.yaml", "a//b", "a/./b", "a/../b", "../a", "a/..", ".", "..", "a\\b", "a\u0000b", "a\u007fb",
    "é/ü.yaml", "shared/device-v1/responsive/interfaces.yaml", "A/B.YAML", "a/b/", " a", "a ", "a\nb", "x".repeat(1025), "x".repeat(1024),
    "\uD800", "a:b", "C:/x", "a?b", "a#b", "%2e%2e/a",
];
