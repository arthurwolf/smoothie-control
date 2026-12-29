// Writing an edited screen back to a granted SD folder (compiled-screens plan Task 5.3): the YAML plus its compiled
// packs, so the device opens the edit without compiling it. Same order as the firmware's ContentFiles (§3.3): every
// existing pack of the source is removed before the source changes, so a failure never leaves "new source, old pack".
// Only the edited source's packs are touched; the device recompiles screens that depend on it (themes, frames).
// External
import type { CompileDiagnostic, SourceFile } from '@smoothie-control/screen-compiler';
import type { Result } from '@smoothie-control/contracts';
// Ours
import { success, failure, boundary_error } from '../result';
import { find_directory, read_file, remove_file, write_file, type DirectoryHandle } from './directory_source';
import { interface_content_path, SOURCE_PREFIX } from './interface_ids';
import { DEFAULT_PACKAGE_LIMITS } from './source';

const COMPILED_PREFIX = 'data/screens/compiled';
const TARGET_FOLDER = /^(adaptive|round-\d{1,5}|rect-\d{1,5}x\d{1,5})$/u;
const METADATA_NAMES = new Set(['package.yaml', 'interface.yaml', 'config.yaml']);

export interface CardDiagnostic extends CompileDiagnostic { readonly target: string; }
export interface CardSaveReport {
    /** Targets whose pack was written. */
    readonly written: readonly string[];
    readonly diagnostics: readonly CardDiagnostic[];
}
export interface CardSaveRequest {
    /** The granted SD root (read-write). */
    readonly root: DirectoryHandle;
    readonly interface_id: string;
    /** Interface-relative path (`shared/...` names the card-wide library). */
    readonly path: string;
    readonly bytes: Uint8Array;
    /** Compiled for this board target when the card has no target folder yet. */
    readonly preview_target: string;
}

async function target_folders(root: DirectoryHandle): Promise<string[]> {
    const compiled = await find_directory(root, COMPILED_PREFIX);
    if (!compiled) return [];
    const targets: string[] = [];
    for await (const [name, handle] of compiled.entries()) if (handle.kind === 'directory' && TARGET_FOLDER.test(name)) targets.push(name);
    return targets.sort();
}

/**
 * Save one source file. A failed result means the card could not be changed as described; compile errors are not a
 * failure: the YAML is saved, the target gets no pack and the diagnostics are returned.
 */
export async function save_card_source(request: CardSaveRequest): Promise<Result<CardSaveReport>> {
    const { root, path, bytes } = request;
    const card_path = interface_content_path(request.interface_id, path);
    if (!card_path) return failure('invalid_path', `${path} is not a file of an SD interface.`, false);
    const below = card_path.slice(SOURCE_PREFIX.length);
    const is_screen = /\.ya?ml$/u.test(below) && !METADATA_NAMES.has(below.slice(below.lastIndexOf('/') + 1));
    const pack_path = (target: string): string => `${COMPILED_PREFIX}/${target}/${below.replace(/\.ya?ml$/u, '')}.scpk`;
    try {
        const existing = is_screen ? await target_folders(root) : [];
        for (const target of existing) await remove_file(root, pack_path(target));
        await write_file(root, card_path, bytes);
        if (!is_screen) return success({ written: [], diagnostics: [] });
        const { load_screen_compiler } = await import('@smoothie-control/screen-compiler');
        const compiler = await load_screen_compiler();
        const load = async (source: string): Promise<SourceFile | null> => {
            const file = await read_file(root, SOURCE_PREFIX + source);
            if (!file) return null;
            if (file.size > DEFAULT_PACKAGE_LIMITS.max_file_bytes) throw new Error(`${source} is too large.`);
            // The device's filesystem reports whole seconds.
            return { bytes: new Uint8Array(await file.arrayBuffer()), mtime: Math.floor(file.lastModified / 1000) };
        };
        const written: string[] = [];
        const diagnostics: CardDiagnostic[] = [];
        const targets = existing.length ? existing : [request.preview_target];
        for await (const { target, result } of compiler.compile_targets({ source_path: below, targets, pc_stamps: true, load })) {
            if (!result.ok) { diagnostics.push(...result.diagnostics.map(diagnostic => ({ ...diagnostic, target }))); continue; }
            await write_file(root, pack_path(target), result.pack, { create_directories: true });
            written.push(target);
        }
        if (written.length) await write_file(root, `${COMPILED_PREFIX}/FORMAT`, new TextEncoder().encode(`${compiler.format_line}\n`), { create_directories: true });
        return success({ written, diagnostics });
    } catch (error) { return { ok: false, error: boundary_error(error, 'Save screen to the SD folder') }; }
}
