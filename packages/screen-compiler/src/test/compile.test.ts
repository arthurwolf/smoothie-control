// External
import { describe, expect, test } from 'bun:test';
// Ours
import { compile_source, load_screen_compiler, type SourceFile } from '../index';

const GOLDEN = new URL('./golden/', import.meta.url);
/** The modification time tools/screen-compiler/parity_job.sh gave the inputs before sc-compile wrote the golden pack. */
const GOLDEN_MTIME = 1_700_000_000;

async function golden_reader(): Promise<(path: string) => SourceFile | null> {
    const files = new Map<string, SourceFile>();
    for (const path of ['3d-printer/home.yaml', '3d-printer/package.yaml']) {
        const bytes = new Uint8Array(await Bun.file(new URL(`src/${path}`, GOLDEN)).arrayBuffer());
        files.set(path, { bytes, mtime: GOLDEN_MTIME });
    }
    return path => files.get(path) ?? null;
}

describe('screen compiler module', () => {
    test('compiles home.yaml for round-360 byte-identically to sc-compile', async () => {
        const result = await compile_source({ source_path: '3d-printer/home.yaml', target: 'round-360', read: await golden_reader(), pc_stamps: true });
        expect(result.diagnostics).toEqual([]);
        const golden = new Uint8Array(await Bun.file(new URL('home.round-360.scpk', GOLDEN)).arrayBuffer());
        expect(result.ok).toBe(true);
        if (result.ok) expect(Buffer.from(result.pack).equals(golden)).toBe(true);
    });

    test('names the source line of a broken screen and returns no pack', async () => {
        const broken = new TextEncoder().encode('schema_version: "0.1"\nid: "broken"\nroot:\n  kind: "container"\n  children:\n    - kind: "text"\n   text: "misindented"\n');
        const result = await compile_source({ source_path: 'a/broken.yaml', target: 'rect-800x480', read: path => path === 'a/broken.yaml' ? { bytes: broken, mtime: 0 } : null });
        expect(result.ok).toBe(false);
        expect('pack' in result).toBe(false);
        expect(result.diagnostics[0]?.line).toBe(7);
        expect(result.diagnostics[0]?.code).toBeTruthy();
    });

    test('reports a missing source, an unknown target and a throwing reader', async () => {
        const missing = await compile_source({ source_path: 'a/none.yaml', target: 'round-360', read: () => null });
        expect(missing.ok).toBe(false);
        expect(missing.diagnostics.length).toBeGreaterThan(0);
        const target = await compile_source({ source_path: 'a/none.yaml', target: 'square-3', read: () => null });
        expect(target.diagnostics[0]?.code).toBe('argument');
        const thrown = await compile_source({ source_path: 'a/none.yaml', target: 'round-360', read: () => { throw new Error('disk gone'); } });
        expect(thrown.diagnostics[0]?.code).toBe('source_read');
        expect(thrown.diagnostics[0]?.message).toContain('disk gone');
    });

    test('lists board targets and the FORMAT line', async () => {
        const compiler = await load_screen_compiler();
        expect(compiler.board_targets).toContain('round-360');
        expect(compiler.format_line).toMatch(/^scpk 1 abi \d+ registry [0-9a-f]{64}$/);
    });

    test('loads files requested by the compiler through an asynchronous reader', async () => {
        const read = await golden_reader();
        const compiler = await load_screen_compiler();
        const result = await compiler.compile_with_loader({ source_path: '3d-printer/home.yaml', target: { shape: 'round', width: 360, height: 360 }, pc_stamps: true }, async path => read(path));
        const direct = compiler.compile_source({ source_path: '3d-printer/home.yaml', target: 'round-360', read, pc_stamps: true });
        expect(result).toEqual(direct);
    });
});
