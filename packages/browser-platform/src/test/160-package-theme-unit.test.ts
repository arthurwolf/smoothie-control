import { expect, it } from 'bun:test';
import { DEFAULT_LIMITS, success, type PackageManifest, type ScError } from '@smoothie-control/contracts';
import { decode_theme } from '@smoothie-control/core';
import { load_package_theme } from '../content/package_theme';

const theme_bytes = async (name: string) => new Uint8Array(await Bun.file(new URL(`../../../../themes/${name}.yaml`, import.meta.url)).arrayBuffer());
const material_result = decode_theme(await theme_bytes('material-dark'), DEFAULT_LIMITS);
const cyberpunk_result = decode_theme(await theme_bytes('cyberpunk-dark'), DEFAULT_LIMITS);
if (!material_result.ok || !cyberpunk_result.ok) throw new Error('Built-in theme fixture is invalid');
const material = material_result.value;
const package_theme = { ...cyberpunk_result.value, components: { bespoke: { root: { background: 'surface', radius: 7 } } } };
const manifest: PackageManifest = { schema_version: '0.1', package_id: 'theme-fixture', package_version: '1', entry_screen: 'home.yaml', theme: 'theme.yaml', files: [] };
const reports: ScError[] = [];
const repository = { read: async () => success(new TextEncoder().encode(JSON.stringify(package_theme))) };
const input = { repository, revision: 'theme-fixture', manifest, base: material, limits: DEFAULT_LIMITS, signal: new AbortController().signal, report: (error: ScError) => reports.push(error) };

it('keeps the package default when no explicit user theme is supplied', async () => {
 const resolved = await load_package_theme(input);
 expect(resolved.colors.background).toBe(package_theme.colors.background);
 expect(resolved.components?.bespoke?.root?.radius).toBe(7);
});

it('applies the explicit user palette and typography above package defaults while preserving custom parts', async () => {
 const resolved = await load_package_theme({ ...input, user_override: material });
 expect(resolved.colors).toEqual(material.colors);
 expect(resolved.text.body).toEqual(material.text.body);
 expect(resolved.components?.bespoke?.root?.radius).toBe(7);
 expect(reports).toEqual([]);
});

it('applies the explicit preference when a package has no theme file', async () => {
 const resolved = await load_package_theme({ ...input, manifest: { ...manifest, theme: undefined }, base: package_theme, user_override: material });
 expect(resolved.colors.background).toBe(material.colors.background);
});

it('keeps the selected preference when the package theme is malformed and reports the failure', async () => {
 const errors: ScError[] = [];
 const resolved = await load_package_theme({ ...input, base: package_theme, user_override: material, repository: { read: async () => success(new TextEncoder().encode('invalid: theme')) }, report: error => errors.push(error) });
 expect(resolved.colors.background).toBe(material.colors.background);
 expect(errors.length).toBeGreaterThan(0);
});
