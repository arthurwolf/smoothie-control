import { createHash } from "node:crypto";
import { mkdir, readdir, rename } from "node:fs/promises";
import { join } from "node:path";
import type { ScreenReviewContext } from "./request-context";
import { REVIEW_REQUEST_SETTINGS } from "./gateway-review";

export interface CapturedReviewCase {
    readonly context: ScreenReviewContext;
    readonly png: Uint8Array;
    readonly prompt: string;
    readonly source: string;
    readonly request_context: string;
    readonly renderer_revision: string;
}

interface SavedReviewRevision {
    readonly directory: string;
    readonly input_digest: string;
}

export interface StoredReviewCase extends SavedReviewRevision {
    readonly previous: readonly SavedReviewRevision[];
    readonly image_digest: string;
}

/** Hash ordered, independently length-delimited inputs to avoid ambiguous concatenation. */
function hash_parts(parts: readonly (string | Uint8Array)[]): string {
    const digest = createHash("sha256");
    for (const part of parts) {
        const bytes = Buffer.from(part);
        digest.update(String(bytes.byteLength)).update(":").update(bytes);
    }
    return digest.digest("hex");
}

/** Write one complete file before exposing it to readers. */
export async function atomic_write(path: string, content: string | Uint8Array): Promise<void> {
    const temporary = path + "." + crypto.randomUUID() + ".tmp";
    try {
        await Bun.write(temporary, content);
        await rename(temporary, path);
    } finally {
        const leftover = Bun.file(temporary);
        if (await leftover.exists()) await leftover.delete();
    }
}

/** Publish a captured input revision before any model call refers to it. */
export async function store_review_case(root: string, captured: CapturedReviewCase): Promise<StoredReviewCase> {
    const image_digest = createHash("sha256").update(captured.png).digest("hex");
    const inputs = [
        captured.prompt, captured.request_context, captured.source, image_digest,
        JSON.stringify(REVIEW_REQUEST_SETTINGS),
    ];
    const case_directory = join(root, "cases", hash_parts([captured.context.case_id]));
    const input_digest = hash_parts(inputs);
    const directory = join(case_directory, input_digest);
    // Older runs included the renderer build fingerprint in the key. Verify
    // those keys against the current request so identical reviews remain usable.
    const previous: SavedReviewRevision[] = [];
    const manifests = await readdir(case_directory).catch((error: NodeJS.ErrnoException) => {
        if (error.code === "ENOENT") return [];
        throw error;
    });
    for (const digest of manifests.sort()) {
        if (digest === input_digest || !/^[a-f0-9]{64}$/.test(digest)) continue;
        const legacy_directory = join(case_directory, digest);
        const metadata = await read_saved_json(join(legacy_directory, "case.json"));
        if (!metadata || typeof metadata.renderer_revision !== "string") continue;
        const legacy_digest = hash_parts([metadata.renderer_revision, ...inputs]);
        if (digest === legacy_digest && metadata.input_digest === legacy_digest) {
            previous.push({ directory: legacy_directory, input_digest: legacy_digest });
        }
    }
    const current = await read_saved_json(join(directory, "case.json"));
    if (current?.input_digest === input_digest) return { directory, input_digest, image_digest, previous };
    const existing = previous.shift();
    if (existing) return { ...existing, image_digest, previous };
    await mkdir(directory, { recursive: true });
    await atomic_write(join(directory, "image.png"), captured.png);
    await atomic_write(join(directory, "prompt.txt"), captured.prompt);
    await atomic_write(join(directory, "request.txt"), captured.request_context);
    await atomic_write(join(directory, "source.yaml"), captured.source);
    await atomic_write(join(directory, "case.json"), JSON.stringify({
        schema_version: 1, ...captured.context, renderer_revision: captured.renderer_revision,
        input_digest, image_digest, image: "image.png", prompt: "prompt.txt", request_context: "request.txt",
        source: "source.yaml", request_settings: REVIEW_REQUEST_SETTINGS,
    }, null, 2) + "\n");
    return { directory, input_digest, image_digest, previous };
}

async function read_saved_json(path: string): Promise<Record<string, unknown> | undefined> {
    try {
        const value: unknown = await Bun.file(path).json();
        if (value && typeof value === "object" && !Array.isArray(value)) return value as Record<string, unknown>;
    } catch (error) {
        if (!(error instanceof SyntaxError) && (error as NodeJS.ErrnoException).code !== "ENOENT") throw error;
    }
}

export async function has_saved_review(stored: StoredReviewCase, filename: string, model: string): Promise<boolean> {
    for (const revision of [stored, ...stored.previous]) {
        const prior = await read_saved_json(join(revision.directory, filename));
        if (prior?.status === "ok" && prior.model === model && prior.input_digest === revision.input_digest) return true;
    }
    return false;
}
