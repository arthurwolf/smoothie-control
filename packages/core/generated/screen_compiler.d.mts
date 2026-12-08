/** Declaration of the Emscripten module built by native/wasm/build_screen_compiler.sh (screen_compiler.mjs + .wasm). */
export interface ScreenCompilerModule {
    readonly HEAPU8: Uint8Array;
    /** Set by the host before sc_compile: serves a source file by its path below `src/`. */
    sc_read?: (path: string) => { readonly bytes: Uint8Array; readonly mtime: number } | null;
    /** Set by the module when sc_read threw. */
    sc_read_error?: unknown;
    UTF8ToString(pointer: number): string;
    _sc_alloc(size: number): number;
    _sc_free(pointer: number): void;
    _sc_compile(source: number, source_length: number, target: number, target_length: number, pc_stamps: number): number;
    _sc_pack_data(): number;
    _sc_pack_size(): number;
    _sc_diagnostics(): number;
    _sc_format_line(): number;
    _sc_board_targets(): number;
}
export default function create_screen_compiler_module(overrides?: Record<string, unknown>): Promise<ScreenCompilerModule>;
