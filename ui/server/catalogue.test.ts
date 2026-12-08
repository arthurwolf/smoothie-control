import { expect, test } from 'bun:test';
import { digest, readCatalogue } from './catalogue';
import { splitScreenNotes } from './screen_notes';

test('review catalogue includes block and compact screen YAML but excludes metadata', () => {
    const paths = new Set(readCatalogue(new URL('../..', import.meta.url).pathname).map(screen => screen.path));
    expect(paths.has('examples/interface-sets/cnc/shared/machine-v1/preferences.yaml')).toBe(true);
    expect(paths.has('examples/interface-sets/cnc/absolute-move.yaml')).toBe(true);
    expect(paths.has('examples/interface-sets/cnc/package.yaml')).toBe(false);
});

test('shared task review retains each consumer and hashes the canonical source', async () => {
    const root = new URL('./test-fixtures/shared-task/', import.meta.url);
    const sourcePath = 'examples/shared-screens/machine-v1/preferences.yaml';
    const sha256 = digest(new Uint8Array(await Bun.file(new URL(sourcePath, root)).arrayBuffer()));
    const screens = readCatalogue(root.pathname);
    expect(screens).toHaveLength(2);
    for (const [index, family] of ['cnc', 'laser'].entries()) {
        expect(screens[index]).toMatchObject({
            path: `examples/interface-sets/${family}/shared/machine-v1/preferences.yaml`,
            packageRoot: `examples/interface-sets/${family}`,
            route: 'shared/machine-v1/preferences.yaml',
            sourcePath,
            sha256,
        });
    }
});

test('forwarding stubs are not listed as screens', () => {
    const screens = readCatalogue(new URL('./test-fixtures/shared-task/', import.meta.url).pathname);
    expect(screens.some(screen => screen.path.endsWith('/cnc/preferences.yaml'))).toBe(false);
});

test('review notes are exposed and do not change a screen version', () => {
    const bare = '# Generated\nid: "a"\n';
    const notes = '# --- screen notes ---\n# description: "About: this"\n# paths:\n#   - "Home > [Go] A"\n# --- end screen notes ---\n';
    expect(splitScreenNotes(notes + bare)).toEqual({ content: bare, notes: { description: 'About: this', paths: ['Home > [Go] A'] } });
    expect(digest(Buffer.from(notes + bare))).toBe(digest(Buffer.from(bare)));
});

test('every catalogued screen carries review notes', () => {
    const missing = readCatalogue(new URL('../..', import.meta.url).pathname)
        .filter(screen => !screen.notes?.description || !screen.notes.paths.length).map(screen => screen.path);
    expect(missing).toEqual([]);
});
