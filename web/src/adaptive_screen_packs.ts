// External
import { parse_interface_id, type BrowserApplicationConfig } from '@smoothie-control/browser-platform';

interface PackedScreen {
    readonly bytes: number;
    readonly sha256: string;
    readonly source_sha256: string;
    readonly registry_sha256: string;
    readonly dependencies: readonly string[];
}

const indexes = import.meta.glob<Record<string, PackedScreen>>('../adaptive-packs/index.json', {
    eager: true, import: 'default',
});
const index = indexes['../adaptive-packs/index.json'];
const urls = import.meta.glob<string>('../adaptive-packs/**/*.scpk', {
    eager: true, query: '?url&no-inline', import: 'default',
});
const MAX_RETAINED_PACKS = 8;
const MAX_RETAINED_BYTES = 256 * 1024;
// Small YAML files (including legacy route aliases) decode more cheaply than an
// additional pack request. Reserve compiled delivery for relatively large screens.
const MIN_SOURCE_BYTES_FOR_PACK = 64 * 1024;

/** Decode a build-generated SHA-256 value into wire bytes. */
function digest_bytes(hex: string): Uint8Array {
    return Uint8Array.from({length: 32}, (_, index) => Number.parseInt(hex.slice(index * 2, index * 2 + 2), 16));
}

/** Read exactly the indexed number of bytes, including when no Content-Length is sent. */
async function read_pack(response: Response, size: number): Promise<Uint8Array | undefined> {
    if (!response.ok || !response.body) return undefined;
    const bytes = new Uint8Array(size);
    const reader = response.body.getReader();
    let offset = 0;
    try {
        while (true) {
            const chunk = await reader.read();
            if (chunk.done) return offset === size ? bytes : undefined;
            if (chunk.value.length > size - offset) return undefined;
            bytes.set(chunk.value, offset);
            offset += chunk.value.length;
        }
    } finally {
        await reader.cancel();
        reader.releaseLock();
    }
}

/** Only the build-owned index can nominate a pack. Dependencies come from the selected interface. */
export function adaptive_screen_packs(config: Pick<BrowserApplicationConfig, 'content_files' | 'crypto' | 'environment'>): NonNullable<BrowserApplicationConfig['adaptive_screen_pack']> {
    const {content_files, crypto, environment} = config;
    // Only delivered, digest-checked bytes are retained. Effective source and dependency
    // identity are checked on every use, including after edits in another browser tab.
    const retained = new Map<string, Uint8Array>();
    let retained_bytes = 0;
    const digest = async (bytes: Uint8Array): Promise<Uint8Array> =>
        new Uint8Array(await crypto.subtle.digest('SHA-256', Uint8Array.from(bytes)));

    /** Reuse immutable bytes without retaining definitions, scenes, or parameter tuples. */
    async function load_bytes(url: string, entry: PackedScreen, signal: AbortSignal): Promise<Uint8Array | undefined> {
        const cached = retained.get(entry.sha256);
        if (cached) {
            retained.delete(entry.sha256);
            retained.set(entry.sha256, cached);
            return cached;
        }
        const bytes = await read_pack(await environment.fetch(url, {signal}), entry.bytes);
        if (!bytes || signal.aborted) return undefined;
        const actual = await digest(bytes);
        if (signal.aborted || digest_bytes(entry.sha256).some((byte, index) => byte !== actual[index])) return undefined;
        if (bytes.byteLength <= MAX_RETAINED_BYTES && !retained.has(entry.sha256)) {
            while (retained.size >= MAX_RETAINED_PACKS || retained_bytes + bytes.byteLength > MAX_RETAINED_BYTES) {
                const oldest = retained.entries().next().value;
                if (!oldest) break;
                retained.delete(oldest[0]);
                retained_bytes -= oldest[1].byteLength;
            }
            retained.set(entry.sha256, bytes);
            retained_bytes += bytes.byteLength;
        }
        return bytes;
    }
    return async ({interface_id, path, max_bytes, effective_source, cached_screen_source_sha256, signal}) => {
        if (effective_source.byteLength < MIN_SOURCE_BYTES_FOR_PACK) return undefined;
        const parsed = parse_interface_id(interface_id);
        if (parsed?.root !== 'builtin' || !crypto.subtle || !index) return undefined;
        const prefix = parsed.folder + '/';
        const source_path = path.startsWith('shared/') ? path : prefix + path;
        const entry = index[source_path];
        const url = urls['../adaptive-packs/' + source_path.replace(/\.ya?ml$/u, '.scpk')];
        if (!entry || !url || entry.bytes > max_bytes || entry.source_sha256 === cached_screen_source_sha256) return undefined;
        const actual = await digest(effective_source);
        if (signal.aborted || digest_bytes(entry.source_sha256).some((byte, index) => byte !== actual[index])) return undefined;
        const read_dependency = async (dependency: string) => {
            const local_path = dependency.startsWith('shared/') ? dependency :
                dependency.startsWith(prefix) ? dependency.slice(prefix.length) : undefined;
            if (!local_path || signal.aborted) return undefined;
            const result = await content_files.read(interface_id, local_path, max_bytes, signal);
            if (!result.ok) return undefined;
            return [dependency, {size: result.value.byteLength, sha256: await digest(result.value)}] as const;
        };
        const [bytes, dependency_entries] = await Promise.all([
            load_bytes(url, entry, signal),
            Promise.all(entry.dependencies.map(read_dependency)),
        ]);
        const dependencies: Record<string, {size: number; sha256: Uint8Array}> = Object.create(null);
        for (const dependency of dependency_entries) {
            if (!dependency) return undefined;
            dependencies[dependency[0]] = dependency[1];
        }
        if (!bytes || signal.aborted) return undefined;
        return {bytes, source_path, expected_pack_sha256: entry.sha256, registry_sha256: digest_bytes(entry.registry_sha256), dependencies};
    };
}
