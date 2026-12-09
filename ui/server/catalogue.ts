import { join, relative, resolve } from 'node:path';
import { existsSync, readdirSync, readFileSync, statSync } from 'node:fs';
import { REVIEW_DISPLAYS } from '../src/review_displays';
import type { Screen } from '../src/model';
import { splitScreenNotes } from './screen_notes';

const screenRoots = ['examples', 'demos', 'firmware/content/system'];
/** Version of a screen as reviewed: editing its review notes keeps existing verdicts. */
const digest = (bytes: Uint8Array): string => new Bun.CryptoHasher('sha256')
    .update(splitScreenNotes(Buffer.from(bytes).toString('utf8')).content).digest('hex');

interface ScreenDocument {
    id: string;
    root: object;
    title?: string;
    parameters?: Record<string, { default?: string; values?: string[] }>;
    extensions?: Record<string, unknown>;
}

/** Recognize a screen mapping independent of its YAML serialization. */
function isScreenDocument(value: unknown): value is ScreenDocument {
    if (!value || typeof value !== 'object' || !('id' in value) || !('root' in value)) return false;
    return typeof value.id === 'string' && value.id.length > 0
        && !!value.root && typeof value.root === 'object' && !Array.isArray(value.root);
}

/** Forwarding stubs are not screens and are never reviewed on their own. */
const isRouteAlias = (doc: ScreenDocument): boolean => doc.extensions?.['smoothie-control:route-alias'] !== undefined;

/** Shared machine tasks a set activates, from its manifest. */
function sharedTasks(root: string, packageRoot: string): string[] {
    const manifest = join(root, packageRoot, 'package.yaml');
    if (!existsSync(manifest)) return [];
    const parsed = Bun.YAML.parse(readFileSync(manifest, 'utf8')) as { required_content?: unknown };
    const required = Array.isArray(parsed?.required_content) ? parsed.required_content : [];
    return required.filter((item): item is string => typeof item === 'string'
        && item.startsWith('shared/machine-v1/') && item.endsWith('.yaml'));
}

interface CachedScreen { modified: number; changed: number; size: number; screen?: Screen }
let cached = new Map<string, CachedScreen>();

export function readCatalogue(root: string): Screen[] {
    root = resolve(root);
    const next = new Map<string, CachedScreen>();
    for (const prefix of screenRoots) {
        for (const entry of readdirSync(join(root, prefix), { recursive: true, withFileTypes: true })) {
            if (!entry.isFile() || !entry.name.endsWith('.yaml')) continue;
            const source = join(entry.parentPath, entry.name);
            const path = relative(root, source);
            if (path.startsWith('demos/c6-compact/')) continue;
            const stats = statSync(source);
            const cachedScreen = cached.get(source);
            if (cachedScreen?.modified === stats.mtimeMs && cachedScreen.changed === stats.ctimeMs && cachedScreen.size === stats.size) {
                next.set(source, cachedScreen);
                continue;
            }
            const stamp = { modified: stats.mtimeMs, changed: stats.ctimeMs, size: stats.size };
            const bytes = readFileSync(source);
            const doc: unknown = Bun.YAML.parse(bytes.toString('utf8'));
            if (!isScreenDocument(doc) || isRouteAlias(doc)) {
                next.set(source, stamp);
                continue;
            }
            const parts = path.split('/');
            const packageRoot = parts.slice(0, parts[1] === 'interface-sets' || parts[0] === 'firmware' ? 3 : 2).join('/');
            const route = path.slice(packageRoot.length + 1);
            const args = Object.fromEntries(Object.entries(doc.parameters ?? {}).flatMap(([name, parameter]) => {
                const value = parameter.default ?? parameter.values?.[0];
                return value === undefined ? [] : [[name, String(value)]];
            }));
            const screen: Screen = {
                path, route: parts[1] === 'shared-screens' ? 'shared/' + route : route,
                packageRoot, title: doc.title ?? doc.id ?? entry.name, arguments: args,
                sha256: digest(bytes), presets: REVIEW_DISPLAYS.map(preset => preset.id),
                notes: splitScreenNotes(bytes.toString('utf8')).notes,
            };
            next.set(source, { ...stamp, screen });
        }
    }
    cached = next;
    const screens: Screen[] = [];
    for (const { screen } of next.values()) {
        if (!screen) continue;
        if (!screen.route.startsWith('shared/machine-v1/')) screens.push(screen);
    }
    // A shared machine task is reviewed once per set that uses it, on that set's machine.
    const sets = join(root, 'examples/interface-sets');
    for (const entry of existsSync(sets) ? readdirSync(sets, { withFileTypes: true }) : []) {
        if (!entry.isDirectory()) continue;
        const packageRoot = 'examples/interface-sets/' + entry.name;
        for (const route of sharedTasks(root, packageRoot)) {
            const file = contentFile(root, packageRoot, route);
            const canonical = file ? next.get(file)?.screen : undefined;
            if (!canonical) continue;
            screens.push({ ...canonical, path: packageRoot + '/' + route, packageRoot, sourcePath: canonical.path });
        }
    }
    return screens.sort((left, right) => left.path.localeCompare(right.path));
}

export function contentFile(root: string, packageRoot: string, route: string): string | undefined {
    if (!/^[\w./-]+$/.test(route) || route.split('/').some(part => !part || part === '.' || part === '..')) return;
    if (packageRoot !== 'firmware/content/system' && !/^(?:examples|demos)\/[\w-]+(?:\/[\w-]+)?$/.test(packageRoot)) return;
    if (!/\.(?:yaml|png|jpe?g|svg|webp|gif|txt|scpk)$/.test(route)) return;
    return route.startsWith('shared/')
        ? resolve(root, 'examples/shared-screens', route.slice('shared/'.length))
        : resolve(root, packageRoot, route);
}

export {digest};
