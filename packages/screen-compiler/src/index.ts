// The browser/PC screen compiler: the C++ sc_compiler library (native/core) built with Emscripten
// (native/wasm/build_screen_compiler.sh). Its packs are byte-identical to sc-compile's for the same files and stamps.
// Imports stay relative and dependency-free: `bun tools/screens-compile.ts` runs in snapshots without node_modules.
// External
import type { Viewport } from '@smoothie-control/contracts';
// Ours
import create_screen_compiler_module, { type ScreenCompilerModule } from '../../core/generated/screen_compiler.mjs';

/** A source file as the caller's filesystem reports it; `mtime` (whole seconds) and the byte length become pack stamps. */
export interface SourceFile { readonly bytes: Uint8Array; readonly mtime: number; }
export interface CompileDiagnostic { readonly path: string; readonly line: number; readonly column: number; readonly code: string; readonly message: string; }
/** A target key (`round-360`, `rect-800x480`, `adaptive`) or the viewport it names; only shape and size select a pack. */
export type CompileTarget = string | Pick<Viewport, 'shape' | 'width' | 'height'>;
export interface CompileRequest {
    /** Path below `data/screens/src/`. */
    readonly source_path: string;
    readonly target: CompileTarget;
    /** Mark stamps as taken by a PC tool (the device then hashes once and restamps). Defaults to true. */
    readonly pc_stamps?: boolean;
}
export interface CompileInput extends CompileRequest { readonly read: (path: string) => SourceFile | null; }
export type CompileResult =
    | { readonly ok: true; readonly pack: Uint8Array; readonly diagnostics: readonly CompileDiagnostic[] }
    | { readonly ok: false; readonly diagnostics: readonly CompileDiagnostic[] };

/** A screen reads its own source, package.yaml, theme, frame and the theme's bounded `extends` chain. */
const MAX_LOADED_FILES = 64;

export function target_key(target: CompileTarget): string {
    if (typeof target === 'string') return target;
    return target.shape === 'round' ? `round-${target.width}` : `rect-${target.width}x${target.height}`;
}

interface TargetBatch extends Omit<CompileRequest, 'target'> {
    readonly targets: readonly string[];
    readonly load: (path: string) => Promise<SourceFile | null>;
}

interface TargetResult {
    readonly target: string;
    readonly result: CompileResult;
}

/** One compiler instance owns one Wasm heap and one synchronous read callback. */
export class ScreenCompiler {
    private readonly encoder = new TextEncoder();
    readonly board_targets: readonly string[];
    /** The content of `compiled/FORMAT`, without the newline. */
    readonly format_line: string;
    private is_broken = false;

    constructor(private readonly module: ScreenCompilerModule) {
        this.board_targets = module.UTF8ToString(module._sc_board_targets()).split(',');
        this.format_line = module.UTF8ToString(module._sc_format_line());
    }

    /** True after the module aborted (out of memory); load a new compiler. */
    get broken(): boolean { return this.is_broken; }

    /** Copy only the final pack into caller-owned memory. */
    compile_source(input: CompileInput): CompileResult {
        const failed = (code: string, message: string): CompileResult =>
            ({ ok: false, diagnostics: [{ path: input.source_path, line: 0, column: 0, code, message }] });
        if (this.is_broken) return failed('compiler_aborted', 'The screen compiler stopped after an earlier failure.');
        const module = this.module;
        if (module.sc_read) return failed('compiler_busy', 'The screen compiler is already reading another source.');
        const allocated: number[] = [];
        const write = (text: string): [number, number] => {
            const bytes = this.encoder.encode(text);
            const pointer = module._sc_alloc(bytes.length || 1);
            if (!pointer) throw new Error('Could not allocate the screen compiler input.');
            allocated.push(pointer);
            module.HEAPU8.set(bytes, pointer);
            return [pointer, bytes.length];
        };
        module.sc_read = input.read;
        module.sc_read_error = undefined;
        try {
            const source = write(input.source_path);
            const target = write(target_key(input.target));
            const status = module._sc_compile(...source, ...target, input.pc_stamps === false ? 0 : 1);
            const read_error: unknown = module.sc_read_error;
            if (read_error !== undefined) return failed('source_read', read_error instanceof Error ? read_error.message : String(read_error));
            if (status === 3) return failed('argument', `Invalid target key '${target_key(input.target)}'.`);
            if (status !== 0) return { ok: false, diagnostics: JSON.parse(module.UTF8ToString(module._sc_diagnostics())) as CompileDiagnostic[] };
            const data = module._sc_pack_data();
            return { ok: true, pack: module.HEAPU8.slice(data, data + module._sc_pack_size()), diagnostics: [] };
        } catch (error) {
            // A trap leaves the module's memory in an unknown state.
            this.is_broken = true;
            return failed('compiler_aborted', error instanceof Error ? error.message : String(error));
        } finally {
            module.sc_read = undefined;
            if (!this.is_broken) for (const pointer of allocated) module._sc_free(pointer);
        }
    }

    /**
     * Compile with an asynchronous filesystem (the browser's): the compiler reads synchronously, so each pass records the
     * files it asked for that are not loaded yet, loads them and compiles again until none is missing.
     */
    async compile_with_loader(request: CompileRequest, load: (path: string) => Promise<SourceFile | null>): Promise<CompileResult> {
        return this.compile_loaded({ request, load, files: new Map() });
    }

    /** Share a bounded snapshot only for this source and save. Yield packs one
     * at a time so callers can write each before compiling the next size. */
    async *compile_targets(batch: TargetBatch): AsyncGenerator<TargetResult> {
        const { source_path, pc_stamps, load } = batch;
        const files = new Map<string, SourceFile | null>();
        for (const target of batch.targets) {
            const request: CompileRequest = { source_path, target, ...(pc_stamps === undefined ? {} : { pc_stamps }) };
            yield { target, result: await this.compile_loaded({ request, load, files }) };
        }
    }

    /** Discover dependencies through the shared compiler, including absent files. */
    private async compile_loaded({ request, load, files }: {
        request: CompileRequest;
        load: TargetBatch['load'];
        files: Map<string, SourceFile | null>;
    }): Promise<CompileResult> {
        const requested = new Set<string>();
        for (;;) {
            const wanted = new Set<string>();
            const result = this.compile_source({ ...request, read: path => {
                requested.add(path);
                if (!files.has(path)) wanted.add(path);
                return files.get(path) ?? null;
            } });
            if (this.broken || !wanted.size) return result;
            if (requested.size > MAX_LOADED_FILES)
                return { ok: false, diagnostics: [{ path: request.source_path, line: 0, column: 0, code: 'dependency_limit', message: 'The screen reads too many files.' }] };
            try {
                // Other target sizes may have needed different dependencies.
                if (files.size + wanted.size > MAX_LOADED_FILES) {
                    for (const path of files.keys()) if (!requested.has(path)) files.delete(path);
                }
                for (const path of wanted) files.set(path, await load(path));
            } catch (error) {
                return { ok: false, diagnostics: [{ path: request.source_path, line: 0, column: 0, code: 'source_read', message: error instanceof Error ? error.message : String(error) }] };
            }
        }
    }
}

let loading: Promise<ScreenCompiler> | undefined;
/** The shared compiler instance, instantiated on first use and replaced after an abort. */
export async function load_screen_compiler(): Promise<ScreenCompiler> {
    const previous = loading;
    if (previous) {
        const current = await previous.catch(() => undefined);
        if (current && !current.broken) return current;
        if (loading && loading !== previous) return loading;
    }
    loading = create_screen_compiler_module().then(module => new ScreenCompiler(module));
    return loading;
}

export async function compile_source(input: CompileInput): Promise<CompileResult> {
    return (await load_screen_compiler()).compile_source(input);
}
