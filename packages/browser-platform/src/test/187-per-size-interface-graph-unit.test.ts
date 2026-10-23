// External
import { describe, expect, it } from 'bun:test';
// Ours
import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type PackageManifest } from '@smoothie-control/contracts';
import { read_interface_graph } from '../composition/interface_graph';
import type { PackageRepository } from '../content/package_repository';
import { success } from '../result';

const screen = (id: string, target?: string) => JSON.stringify({ schema_version: '0.1', id, root: { id: 'root', kind: 'container', children: target ? [{ id: 'go', kind: 'button', text: 'Go', events: { activate: [{ kind: 'navigate', target, mode: 'push' }] } }] : [] } });
const documents: Record<string, string> = {
 'home.yaml': screen('home', 'next.yaml'),
 'home.rect-480x320.yaml': screen('home-wide', 'ghost.yaml'),
 'next.rect-200x100.yaml': screen('next'),
};
/** Only read and pin are used by the graph reader; the rest of the repository surface is irrelevant here. */
const repository = { pin: () => () => undefined, read: async (_revision: string, path: string) => success(new TextEncoder().encode(documents[path] ?? '')) } as unknown as PackageRepository;
const record = (path: string) => ({ path, byte_length: 1, sha256: '0'.repeat(64), media_type: 'application/vnd.smoothie-control.screen+yaml' });
const manifest: PackageManifest = {
 schema_version: '0.1', package_id: 'p', package_version: '1', entry_screen: 'home.yaml',
 files: Object.keys(documents).map(record),
 screens: [
  { logical: 'home.yaml', files: [{ path: 'home.rect-480x320.yaml', shape: 'rect', size: [480, 320] }, { path: 'home.yaml', fallback: true }] },
  { logical: 'next.yaml', files: [{ path: 'next.rect-200x100.yaml', shape: 'rect', size: [200, 100] }] },
 ],
};

describe('interface graph of per-size screens', () => {
 it('should show one node per logical screen, keyed by the logical path', async () => {
  const graph = await read_interface_graph(repository, 'r1', manifest, DEFAULT_LIMITS, COMPONENT_REGISTRY);
  if (!graph.ok) throw new Error(graph.error.message);
  expect(graph.value.nodes.map(node => node.path)).toEqual(['home.yaml', 'next.yaml']);
  expect(graph.value.nodes[0]).toMatchObject({ source_file: 'home.yaml', file_count: 2 });
  expect(graph.value.nodes[1]).toMatchObject({ source_file: 'next.rect-200x100.yaml', file_count: 1 });
 });
 it('should draw edges between logical screens from the representative file and warn about nothing resolvable', async () => {
  const graph = await read_interface_graph(repository, 'r1', manifest, DEFAULT_LIMITS, COMPONENT_REGISTRY);
  if (!graph.ok) throw new Error(graph.error.message);
  expect(graph.value.edges.map(edge => [edge.from, edge.to])).toEqual([['home.yaml', 'next.yaml']]);
  expect(graph.value.warnings).toEqual([]);
 });
 it('should keep a package without screens as one node per file', async () => {
  const plain: PackageManifest = { ...manifest, screens: undefined, files: [record('home.yaml'), record('next.rect-200x100.yaml')] };
  const graph = await read_interface_graph(repository, 'r1', plain, DEFAULT_LIMITS, COMPONENT_REGISTRY);
  if (!graph.ok) throw new Error(graph.error.message);
  expect(graph.value.nodes.map(node => node.path)).toEqual(['home.yaml', 'next.rect-200x100.yaml']);
  expect(graph.value.nodes.every(node => node.source_file === undefined)).toBe(true);
 });
});
