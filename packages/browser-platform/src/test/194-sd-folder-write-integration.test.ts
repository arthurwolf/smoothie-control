// External
import { describe, expect, it } from 'bun:test';
// Ours
import { ContentFiles } from '../content/content_files';
import type { DirectoryHandle } from '../content/directory_source';
import { save_card_source } from '../content/sd_card_screens';
import { discover_sd_interfaces } from '../content/interface_catalogue';
import { DEFAULT_PACKAGE_LIMITS } from '../content/source';
import type { BrowserDatabase } from '../storage/browser_database';
import { FakeCard } from './support/fake_card';

const SOURCE = 'data/screens/src/cnc/home.yaml';
const encode = (text: string): Uint8Array => new TextEncoder().encode(text);
const screen = (label: string): Uint8Array => encode(`schema_version: "0.1"\nid: "home"\nroot:\n  id: "root"\n  kind: "container"\n  children:\n    - id: "label"\n      kind: "text"\n      text: "${label}"\n`);

function staged_card(): FakeCard {
    const card = new FakeCard();
    card.add('data/screens/src/cnc/package.yaml', encode('schema_version: "0.1"\npackage_id: "test.cnc"\npackage_version: "1"\nentry_screen: "home.yaml"\n'));
    card.add(SOURCE, screen('Before'));
    return card;
}
const save = async (card: FakeCard, bytes: Uint8Array) => {
    const result = await save_card_source({ root: card.handle(), interface_id: 'sd:cnc', path: 'home.yaml', bytes, preview_target: 'rect-800x480' });
    if (!result.ok) throw new Error(result.error.message);
    return result.value;
};
const contains = (bytes: Uint8Array | undefined, text: string): boolean => bytes !== undefined && Buffer.from(bytes).includes(text);

describe('saving a screen to an SD folder', () => {
    it('removes existing packs, writes the YAML, then writes a pack for each target folder', async () => {
        const card = staged_card();
        card.add('data/screens/compiled/round-360/cnc/home.scpk', encode('old'));
        card.add('data/screens/compiled/rect-172x640/cnc/other.scpk', encode('other'));
        const report = await save(card, screen('After edit'));
        expect(report.diagnostics).toEqual([]);
        expect([...report.written].sort()).toEqual(['rect-172x640', 'round-360']);
        expect(card.files.get(SOURCE)).toEqual(screen('After edit'));
        expect(card.log.indexOf('remove data/screens/compiled/round-360/cnc/home.scpk')).toBe(0);
        expect(card.log[1]).toBe(`write ${SOURCE}`);
        for (const target of report.written) expect(contains(card.files.get(`data/screens/compiled/${target}/cnc/home.scpk`), 'After edit')).toBe(true);
        expect(card.files.has('data/screens/compiled/rect-800x480/cnc/home.scpk')).toBe(false);
        expect(new TextDecoder().decode(card.files.get('data/screens/compiled/FORMAT'))).toMatch(/^scpk 5 abi 5 registry [0-9a-f]{64}\n$/u);
    });
    it('reads the card once per file and refreshes the snapshot on the next save', async () => {
        const card = staged_card();
        for (const board of ['round-360', 'rect-800x480', 'adaptive']) {
            card.add(`data/screens/compiled/${board}/cnc/home.scpk`, encode('old'));
        }
        for (const label of ['First', 'Second']) {
            card.reads.length = 0;
            const report = await save(card, screen(label));
            expect(report.written.length).toBe(3);
            expect(card.reads.filter(path => path === SOURCE)).toHaveLength(1);
            expect(card.reads.filter(path => path.endsWith('package.yaml'))).toHaveLength(1);
            expect(card.reads.some(path => path.endsWith('.scpk'))).toBe(false);
            for (const board of report.written) {
                expect(contains(card.files.get(`data/screens/compiled/${board}/cnc/home.scpk`), label)).toBe(true);
            }
        }
    });
    it('compiles for the previewed board when the card has no target folder', async () => {
        const card = staged_card();
        const report = await save(card, screen('Preview only'));
        expect(report.written).toEqual(['rect-800x480']);
        expect(contains(card.files.get('data/screens/compiled/rect-800x480/cnc/home.scpk'), 'Preview only')).toBe(true);
    });
    it('saves broken YAML, returns its diagnostics and leaves no pack', async () => {
        const card = staged_card();
        card.add('data/screens/compiled/round-360/cnc/home.scpk', encode('old'));
        const broken = encode('schema_version: "0.1"\nroot: [\n');
        const report = await save(card, broken);
        expect(report.written).toEqual([]);
        expect(report.diagnostics[0]).toMatchObject({ target: 'round-360' });
        expect(report.diagnostics[0]?.code).toBeTruthy();
        expect(card.files.get(SOURCE)).toEqual(broken);
        expect(card.files.has('data/screens/compiled/round-360/cnc/home.scpk')).toBe(false);
    });
    it('keeps the old YAML when an old pack cannot be removed', async () => {
        const card = staged_card();
        card.add('data/screens/compiled/round-360/cnc/home.scpk', encode('old'));
        const handle = card.handle();
        const locked = (directory: DirectoryHandle): DirectoryHandle => ({
            ...directory, entries: () => directory.entries(),
            getDirectoryHandle: async (name, options) => locked(await directory.getDirectoryHandle(name, options)),
            removeEntry: async () => { throw new DOMException('denied', 'NotAllowedError'); },
        });
        const result = await save_card_source({ root: locked(handle), interface_id: 'sd:cnc', path: 'home.yaml', bytes: screen('Denied'), preview_target: 'round-360' });
        expect(result.ok).toBe(false);
        expect(card.files.get(SOURCE)).toEqual(screen('Before'));
    });
    it('offers the granted card with each discovered interface source', async () => {
        const card = staged_card();
        card.add('data/screens/src/cnc/interface.yaml', encode('schema_version: "0.1"\nid: "cnc"\ntitle: "CNC"\ndescription: "Test"\n'));
        const root = card.handle();
        const found = await discover_sd_interfaces(root);
        expect(found.ok).toBe(true);
        if (found.ok) for (const item of found.value.interfaces) expect(item.source().card).toBe(root);
    });
    it('mirrors stored screen edits to the attached card', async () => {
        const files = new ContentFiles({} as BrowserDatabase, DEFAULT_PACKAGE_LIMITS);
        files.use_ephemeral();
        const stored = await files.replace_interface('sd:cnc', [{ path: 'home.yaml', bytes: screen('Before') }]);
        expect(stored.ok).toBe(true);
        const mirrored: string[] = [];
        files.attach_mirror('sd:cnc', async path => { mirrored.push(path); });
        await files.update('sd:cnc', 'home.yaml', () => ({ ok: true, value: undefined }));
        await files.update('sd:cnc', 'home.yaml', () => ({ ok: true, value: screen('Edited') }));
        expect(mirrored).toEqual(['home.yaml']);
        files.attach_mirror('sd:cnc', undefined);
        await files.update('sd:cnc', 'home.yaml', () => ({ ok: true, value: screen('Again') }));
        expect(mirrored).toEqual(['home.yaml']);
    });
});
