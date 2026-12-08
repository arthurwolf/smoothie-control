// `bun run screens:compile`: the sc-compile CLI (tools/screen-compiler/main.cpp) on the Emscripten compiler module, so
// PC staging needs no native binary. Same flags, JSONL lines, files and exit status (0 compiled, 2 diagnostics,
// 3 argument or I/O error); firmware/tests/tooling and tools/screen-compiler/parity_job.sh compare the outputs.
// External
import { mkdirSync, readFileSync, readdirSync, renameSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
// Ours
import { load_screen_compiler, type CompileDiagnostic, type SourceFile } from '../packages/screen-compiler/src/index';

const USAGE = 'screens:compile --src <dir containing src/> --out <dir containing compiled/> (--target <key>)... [--all-board-targets] [--only <path>] [--jsonl]';
const TARGET_KEY = /^(adaptive|round-\d{1,5}|rect-\d{1,5}x\d{1,5})$/u;
const METADATA_NAMES = new Set(['package.yaml', 'interface.yaml', 'config.yaml']);

interface Options { src: string; out: string; targets: string[]; only?: string; jsonl: boolean; all_board_targets: boolean; }
interface Counts { compiled: number; failed: number; }

function stat_of(path: string): { is_file: boolean; is_directory: boolean; mtime: number } | undefined {
    try {
        const status = statSync(path, { bigint: true });
        // st_mtime: whole seconds, rounded down as stat() reports them.
        return { is_file: status.isFile(), is_directory: status.isDirectory(), mtime: Number(status.mtimeNs / 1_000_000_000n) };
    } catch { return undefined; }
}

function read_source(root: string, path: string): SourceFile | null {
    if (!path || path.startsWith('/') || path.includes('..')) return null;
    const status = stat_of(join(root, path));
    if (!status?.is_file) return null;
    return { bytes: readFileSync(join(root, path)), mtime: status.mtime };
}

function list_sources(root: string, prefix = ''): string[] {
    const found: string[] = [];
    for (const entry of readdirSync(join(root, prefix), { withFileTypes: true })) {
        if (entry.name.startsWith('.')) continue;
        const relative = prefix + entry.name;
        if (entry.isDirectory()) { found.push(...list_sources(root, `${relative}/`)); continue; }
        if (!/\.ya?ml$/u.test(entry.name) || METADATA_NAMES.has(entry.name)) continue;
        if (stat_of(join(root, relative))?.is_file) found.push(relative);
    }
    return prefix ? found : found.sort((a, b) => Buffer.compare(Buffer.from(a), Buffer.from(b)));
}

function write_atomic(path: string, bytes: Uint8Array | string): void {
    mkdirSync(dirname(path), { recursive: true });
    const temporary = join(dirname(path), `.${path.slice(dirname(path).length + 1)}.sc-tmp`);
    try { writeFileSync(temporary, bytes); renameSync(temporary, path); }
    catch (error) { rmSync(temporary, { force: true }); throw error; }
}

function parse_options(args: readonly string[]): Options | { error: string } | 'help' {
    const options: Options = { src: '', out: '', targets: [], jsonl: false, all_board_targets: false };
    let error = '';
    for (let k = 0; k < args.length && !error; ++k) {
        const arg = args[k]!;
        const value = (): string | undefined => { const next = args[++k]; if (next === undefined) error = `${arg} needs a value`; return next; };
        if (arg === '--src') options.src = value() ?? '';
        else if (arg === '--out') options.out = value() ?? '';
        else if (arg === '--target') { const target = value(); if (target !== undefined) options.targets.push(target); }
        else if (arg === '--only') options.only = value();
        // Board targets are known only to the module; the marker keeps their position among explicit targets.
        else if (arg === '--all-board-targets') options.targets.push(arg);
        else if (arg === '--jsonl') options.jsonl = true;
        else if (arg === '--help' || arg === '-h') return 'help';
        else error = `Unknown argument ${arg}`;
    }
    if (!error && (!options.src || !options.out)) error = '--src and --out are required';
    return error ? { error } : options;
}

async function run(options: Options, counts: Counts): Promise<number> {
    const emit = (line: object, text: string, stream: 'stdout' | 'stderr' = 'stdout'): void => {
        if (options.jsonl) process.stdout.write(`${JSON.stringify(line)}\n`);
        else process[stream].write(`${text}\n`);
    };
    const summary = (): void => emit({ type: 'summary', ...counts }, `${counts.compiled} compiled, ${counts.failed} failed`);
    const internal = (code: string, message: string): number => {
        emit({ type: 'error', code, message, internal: true }, `screens:compile: ${code}: ${message}`, 'stderr');
        summary();
        return 3;
    };
    const compiler = await load_screen_compiler();
    const targets = [...new Set(options.targets.flatMap(target => target === '--all-board-targets' ? compiler.board_targets : [target]))];
    for (const key of targets) {
        // The module rejects non-canonical keys; probe before compiling anything, as sc-compile does.
        const probe = TARGET_KEY.test(key) ? compiler.compile_source({ source_path: 'probe/probe.yaml', target: key, read: () => null }) : undefined;
        if (!probe || probe.diagnostics[0]?.code === 'argument') return internal('argument', `Invalid target key '${key}' (adaptive, round-<d> or rect-<w>x<h>)`);
    }
    if (targets.length === 0) return internal('argument', 'No target: give --target <key> or --all-board-targets');
    const source_root = join(options.src, 'src');
    if (!stat_of(source_root)?.is_directory) return internal('argument', `Missing source folder ${source_root}`);
    let sources: string[];
    if (options.only !== undefined) {
        if (!stat_of(join(source_root, options.only))?.is_file) return internal('argument', `--only names no file under ${source_root}: ${options.only}`);
        sources = [options.only];
    } else sources = list_sources(source_root);
    for (const target of targets) {
        for (const source of sources) {
            const result = (await load_screen_compiler()).compile_source({ source_path: source, target, pc_stamps: true, read: path => read_source(source_root, path) });
            const relative = `compiled/${target}/${source.replace(/\.ya?ml$/u, '')}.scpk`;
            const pack = join(options.out, relative);
            if (!result.ok) {
                ++counts.failed;
                for (const d of result.diagnostics) report(d, source, target, emit);
                rmSync(pack, { force: true }); // never leave the previous pack beside a source that no longer compiles
                continue;
            }
            write_atomic(pack, result.pack);
            ++counts.compiled;
            emit({ type: 'result', source, target, pack: relative, bytes: result.pack.length }, `ok ${source} ${target} ${result.pack.length} bytes`);
        }
    }
    write_atomic(join(options.out, 'compiled/FORMAT'), `${compiler.format_line}\n`);
    summary();
    return counts.failed ? 2 : 0;
}

function report(d: CompileDiagnostic, source: string, target: string, emit: (line: object, text: string, stream: 'stderr') => void): void {
    emit({ type: 'error', source, target, path: d.path, line: d.line, column: d.column, code: d.code, message: d.message },
        `${d.path}:${d.line}:${d.column}: ${d.code}: ${d.message} (${source}, ${target})`, 'stderr');
}

const options = parse_options(process.argv.slice(2));
if (options === 'help') process.stdout.write(`${USAGE}\n`);
else if ('error' in options) {
    process[process.argv.includes('--jsonl') ? 'stdout' : 'stderr'].write(
        process.argv.includes('--jsonl') ? `${JSON.stringify({ type: 'error', code: 'argument', message: options.error, internal: true })}\n` : `screens:compile: ${options.error}\n`);
    process.exitCode = 3;
} else {
    try { process.exitCode = await run(options, { compiled: 0, failed: 0 }); }
    catch (error) {
        const message = error instanceof Error ? error.message : String(error);
        if (options.jsonl) process.stdout.write(`${JSON.stringify({ type: 'error', code: 'io', message, internal: true })}\n`);
        else process.stderr.write(`screens:compile: internal error: ${message}\n`);
        process.exitCode = 3;
    }
}
