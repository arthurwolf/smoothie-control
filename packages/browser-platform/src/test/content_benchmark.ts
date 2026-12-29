/** Synthetic, in-process measurements. Never opens a real database, device or network connection. */
// External
import Dexie from 'dexie';
import { indexedDB, IDBKeyRange, IDBDatabase as FixtureDatabase } from 'fake-indexeddb';
import { Window } from 'happy-dom';
import type { RenderFrame, RenderNode } from '@smoothie-control/contracts';
import { normalize_content_path } from '@smoothie-control/core';
// Ours
import { Driver, encode, required, screen, theme } from '../../../core/src/test/runtime_helpers';
import { ContentFiles } from '../content/content_files';
import { DEFAULT_PACKAGE_LIMITS } from '../content/source';
import { save_card_source } from '../content/sd_card_screens';
import { AssetCache } from '../render/asset_cache';
import { TextMeasurement } from '../render/text_measurement';
import { SceneRenderer } from '../render/scene_renderer';
import { BrowserDatabase } from '../storage/browser_database';
import { FakeCard } from './support/fake_card';
import { DiagnosticRepository } from '../storage/diagnostic_repository';
import { HostPreview } from '../composition/host_preview';

const interface_id = 'sd:cnc';
const home = 'home.yaml';

/** One result per operation. Counts include the measured loop only. */
function record(operation: string, values: Record<string, number>): void {
    console.log(JSON.stringify({ type: 'result', test: true, operation, ...values }));
}

/** Count content record materializations when replacing a small file alongside 4 MiB of assets. */
async function storage_writes(database: BrowserDatabase): Promise<void> {
    const files = new ContentFiles(database, DEFAULT_PACKAGE_LIMITS);
    const assets = Array.from({ length: 256 }, (_, i) => ({ path: `image-${i}.bin`, bytes: new Uint8Array(16384) }));
    required(await files.replace_interface(interface_id, [...assets, { path: home, bytes: Uint8Array.of(0) }]));
    let rows = 0;
    let bytes = 0;
    database.content_files.hook('reading', row => {
        if (row) {
            ++rows;
            bytes += row.bytes.byteLength;
        }
        return row;
    });
    const start = performance.now();
    for (let i = 1; i <= 20; ++i) required(await files.write(interface_id, home, Uint8Array.of(i)));
    record('store_small_file', { writes: 20, rows, bytes, ms: performance.now() - start });
    if (required(await files.read(interface_id, home, 1))[0] !== 20) throw new Error('Stored byte mismatch');
    files.dispose();
}

/** Measure the same required paths as the stored selection route. The
 * control build runs its original per-file read loop on the same fixtures. */
async function reopen_files(database: BrowserDatabase): Promise<void> {
    const files = new ContentFiles(database, DEFAULT_PACKAGE_LIMITS);
    const id = 'browser:reopen';
    const paths = Array.from({ length: 192 }, (_, index) => 'required-' + index + '.yaml');
    const max_bytes = DEFAULT_PACKAGE_LIMITS.max_file_bytes;
    const signal = new AbortController().signal;
    required(await files.replace_interface(id, paths.map(path => ({ path, bytes: new Uint8Array(8192) }))));
    const prior = transactions;
    try {
        const start = performance.now();
        for (let i = 0; i < 5; ++i) {
            if (typeof files.check_required === 'function') {
                required(await files.check_required({ interface_id: id, paths, max_bytes, signal }));
            } else {
                for (const path of paths) required(await files.read(id, path, max_bytes, signal));
            }
        }
        record('reopen_dependencies', { selections: 5, files: paths.length, transactions: transactions - prior, ms: performance.now() - start });
        if (transactions === prior) throw new Error('No file transaction observed');
    } finally {
        files.dispose();
    }
}

/** Fill a previously empty read-through cache. All documents are generated test bytes. */
async function inventory_inserts(database: BrowserDatabase): Promise<void> {
    for (const ephemeral of [true, false]) {
        const files = new ContentFiles(database, DEFAULT_PACKAGE_LIMITS);
        if (ephemeral) files.use_ephemeral();
        const id = 'browser:http';
        const total = 256;
        const start = performance.now();
        for (let i = 0; i < total; ++i) required(await files.write(id, 'screen-' + i + '.yaml', Uint8Array.of(i)));
        const ms = performance.now() - start;
        if (required(await files.paths(id)).length !== total || required(await files.read(id, 'screen-255.yaml', 1))[0] !== 255) {
            throw new Error('Inserted inventory is incomplete');
        }
        const alias = await files.write(id, 'Screen-255.yaml', Uint8Array.of(0));
        if (alias.ok || alias.error.code !== 'path_collision') throw new Error('Case collision accepted');
        record(ephemeral ? 'insert_memory' : 'insert_persistent', { files: total, ms });
        files.dispose();
    }
}

/** Exercise the real compiled screen module against an in-memory card. */
async function card_writes(): Promise<void> {
    const card = new FakeCard();
    const prefix = 'data/screens/src/cnc/';
    card.add(prefix + 'package.yaml', encode('schema_version: "0.1"\npackage_id: "test.cnc"\npackage_version: "1"\nentry_screen: "home.yaml"\n'));
    const bytes = encode('schema_version: "0.1"\nid: "home"\nroot:\n  id: "root"\n  kind: "container"\n  children: []\n');
    card.add(prefix + home, bytes);
    const targets = ['round-360', 'rect-800x480', 'rect-640x172', 'adaptive'];
    for (const key of targets) card.add(`data/screens/compiled/${key}/cnc/home.scpk`, Uint8Array.of(0));
    const input = { root: card.handle(), path: home, bytes, interface_id, preview_target: targets[0]! };
    required(await save_card_source(input));
    card.reads.length = 0;
    const start = performance.now();
    let packs = 0;
    for (let i = 0; i < 10; ++i) {
        const saved = required(await save_card_source(input));
        if (saved.diagnostics.length || saved.written.length !== targets.length) throw new Error(JSON.stringify(saved));
        packs += saved.written.length;
    }
    const ms = performance.now() - start;
    const reads = card.reads.filter(path => path.startsWith(prefix)).length;
    record('card_save', { saves: 10, packs, source_reads: reads, all_file_reads: card.reads.length, ms });
}

/** Count decoder entries, not image processing time. */
async function reuse_image(database: BrowserDatabase): Promise<void> {
    const files = new ContentFiles(database, DEFAULT_PACKAGE_LIMITS);
    files.use_ephemeral();
    const reference = { interface_id, path: 'example.png' };
    const png = new Uint8Array(24);
    const header = new DataView(png.buffer);
    header.setUint32(0, 0x89504e47);
    header.setUint32(16, 8);
    header.setUint32(20, 8);
    required(await files.write(interface_id, reference.path, png));
    let decodes = 0;
    let closes = 0;
    const cache = new AssetCache(files, async () => {
        ++decodes;
        return { width: 8, height: 8, close() { ++closes; } } as ImageBitmap;
    }, { createObjectURL: () => 'blob:fixture', revokeObjectURL() {} }, 1024, () => undefined);
    for (let i = 0; i < 100; ++i) {
        const lease = required(await cache.acquire(reference));
        lease.release();
        required(await files.write(interface_id, home, Uint8Array.of(i)));
    }
    cache.dispose();
    files.dispose();
    if (decodes !== closes) throw new Error('Leaked image');
    record('edit_other_file', { edits: 100, decodes, closes });
}

/** Deterministic measurement port. Repeat labels while changing only the available width. */
function text_widths(): void {
    let calls = 0;
    let checksum = 0;
    const context = { font: '', measureText(text: string) { ++calls; return { width: text.length * 8 }; } };
    const document = { createElement: () => ({ getContext: () => context }) } as unknown as Document;
    const port = new TextMeasurement(document, theme, () => undefined, () => undefined);
    const start = performance.now();
    for (let width = 80; width < 336; ++width) {
        for (const text of ['Move left', 'Move right', 'Raise tool', 'Lower tool']) {
            const layout = port.layout(text, theme.text.body!, { max_width: width, wrap: 'word' });
            if (!layout) throw new Error('Missing layout');
            checksum += layout.widest + layout.total_lines;
        }
    }
    record('measure_labels', { layouts: 1024, calls, checksum, ms: performance.now() - start });
    port.dispose();
}

/** Use the actual WebAssembly engine, including a dispatch between groups of reads. */
function engine_reads(): void {
    const driver = new Driver();
    driver.load(screen('example'));
    let checksum = 0;
    const start = performance.now();
    for (let event = 0; event < 250; ++event) {
        driver.send({ kind: 'tick' });
        for (let i = 0; i < 40; ++i) checksum += driver.runtime.get_snapshot().stack_depth;
    }
    if (checksum !== 10000) throw new Error('Unexpected stack depth');
    record('engine_status', { events: 250, reads: 10000, checksum, ms: performance.now() - start });
    driver.runtime.dispose();
    const paths = Array.from({ length: 128 }, (_, i) => `shared/fixture/screen-${i}.yaml`);
    const path_start = performance.now();
    for (let i = 0; i < 100; ++i) {
        for (const path of paths) if (required(normalize_content_path(path)) !== path) throw new Error('Path changed');
    }
    record('repeated_paths', { paths: paths.length, checks: 12800, ms: performance.now() - path_start });
}

/** Time focus-only rendering separately from keyboard delivery and real display refresh. */
async function focus_paint(): Promise<void> {
    const window = new Window({ url: 'https://browser-test.invalid' });
    const surface = window.document.createElement('div');
    window.document.body.append(surface);
    const renderer = new SceneRenderer(surface as unknown as HTMLElement, {} as AssetCache, theme, error => {
        throw new Error(error.message);
    });
    try {
        // Distinct node objects, like successive replies from the engine.
        const frames = Array.from({ length: 32 }, (_, focus): RenderFrame => ({
            revision: 1, dirty_regions: [], focus_id: 'action-' + focus,
            viewport: { width: 800, height: 480, scale: 1, density: 1, shape: 'rect', orientation: 'landscape',
                safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } },
            nodes: Array.from({ length: 32 }, (_, i): RenderNode => {
                const bounds = { x: 200 * (i % 4), y: 60 * Math.floor(i / 4), width: 198, height: 58 };
                return {
                    id: 'action-' + i, text: 'Action ' + i, kind: 'button', bounds, clip: { ...bounds },
                    style: { background: '#ffffff', foreground: '#112233', radius: 4, border_width: 1 },
                    a11y: { label: 'Action ' + i },
                    interaction: { focused: i === focus, busy: false, enabled: true, pressed: false, unknown: false },
                };
            }),
        }));
        for (const frame of frames) required(renderer.render(frame));
        const start = performance.now();
        for (let i = 0; i < 32; ++i) for (const frame of frames) required(renderer.render(frame));
        const ms = performance.now() - start;
        const selected = surface.querySelectorAll('[data-focused="true"]');
        if (selected.length !== 1 || selected[0]?.getAttribute('data-node-id') !== 'action-31') {
            throw new Error('Focus was not delivered to the final control');
        }
        record('focus_paint', { frames: 1024, buttons: 32, ms });

        // The small viewport moves over a tall list. Preconstruct independent
        // engine replies so the measurement covers only reconciliation and paint.
        const items = Array.from({ length: 200 }, (_, index) => ({ key: String(index), text: 'part-' + index + '.nc' }));
        const scroll = items.map((item, index): RenderFrame => ({
            revision: 2, dirty_regions: [], viewport: frames[0]!.viewport,
            nodes: [{
                id: 'controller_files', kind: 'list', a11y: { label: 'Files' },
                selected_key: item.key, list_items: items.map(entry => ({ ...entry })),
                style: { border_width: 1 }, clip: { x: 0, y: 0, width: 400, height: 448 },
                bounds: { x: 0, y: -56 * Math.min(index, 192), width: 400, height: 11200 },
                interaction: { focused: true, busy: false, enabled: true, pressed: false, unknown: false },
            }],
        }));
        required(renderer.render(scroll[0]!));
        const first = surface.querySelector('[data-item-key="0"]');
        const list_start = performance.now();
        for (const frame of scroll) required(renderer.render(frame));
        const list_ms = performance.now() - list_start;
        const active = surface.querySelectorAll('[aria-selected="true"]');
        if (!first || first !== surface.querySelector('[data-item-key="0"]') ||
            active.length !== 1 || active[0]?.getAttribute('data-item-key') !== '199' ||
            surface.querySelectorAll('[role="option"]').length !== items.length) {
            throw new Error('File list lost its row identities or selection');
        }
        record('file_list_paint', { frames: scroll.length, rows: items.length, ms: list_ms });
    } finally {
        renderer.dispose();
        await window.happyDOM.close();
    }
}

/** Count a burst of distinct reports and repeated reads by browser subscribers. */
async function subscriber_reads(database: BrowserDatabase): Promise<void> {
    const preview = new HostPreview({
        now_ms: () => 1, set_timeout: () => 1, clear_timeout: () => undefined, emit: () => undefined,
        interface_catalogue: Array.from({ length: 32 }, (_, index) => ({
            schema_version: '0.1', id: String(index), title: 'Interface ' + index, description: 'Synthetic interface',
        })),
        active_interface: () => '31',
    });
    const diagnostics = new DiagnosticRepository(database, () => 1);
    const start = performance.now();
    for (let i = 0; i < 200; ++i) {
        diagnostics.record('test', 'read', { code: 'example_' + i, message: 'Fixture', retryable: false });
    }
    await diagnostics.dispose();
    const write_ms = performance.now() - start;
    const stored = await database.diagnostics.count();
    if (stored !== 200) throw new Error('Missing diagnostic records');
    let rows = 0;
    let reused = 0;
    const first = diagnostics.snapshot();
    const read_start = performance.now();
    for (let i = 0; i < 5000; ++i) {
        const state = preview.state();
        const snapshot = diagnostics.snapshot();
        if (snapshot === first) ++reused;
        if (!state.settings.interfaces) throw new Error('Missing catalogue');
        rows += snapshot.length;
    }
    record('subscriber_reads', { stored, write_ms, rows, reads: 5000, reused, ms: performance.now() - read_start });
    preview.dispose();
}

// Dexie binds the transaction method while opening the database. Install
// the counter on the synthetic implementation before that binding occurs.
let transactions = 0;
const transact = FixtureDatabase.prototype.transaction;
FixtureDatabase.prototype.transaction = function (this: IDBDatabase, ...args: Parameters<IDBDatabase['transaction']>): IDBTransaction {
    ++transactions;
    return transact.apply(this, args);
};
Dexie.dependencies.indexedDB = indexedDB;
Dexie.dependencies.IDBKeyRange = IDBKeyRange;
const database = new BrowserDatabase(`test-content-benchmark-${crypto.randomUUID()}`, () => undefined);
try {
    await storage_writes(database);
    await reopen_files(database);
    await inventory_inserts(database);
    await card_writes();
    await reuse_image(database);
    text_widths();
    engine_reads();
    await subscriber_reads(database);
    await focus_paint();
} finally {
    database.close();
    FixtureDatabase.prototype.transaction = transact;
    await database.delete();
}
