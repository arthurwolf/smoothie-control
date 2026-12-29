import { expect, test } from 'bun:test';
import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type ComponentRegistry, type Limits, type PackageMetadata } from '@smoothie-control/contracts';
import { read_interface_graph } from '../composition/interface_graph';
import type { ContentFiles } from '../content/content_files';
import { failure, success } from '../result';

test('reading the screen map lets other work run between two screens', async () => {
  // SYNTHETIC files that answer at once; unreadable ones are enough, the pause comes before each read.
  const paths = ['a.yaml', 'b.yaml', 'c.yaml'];
  const order: string[] = [];
  const files = {
    generation: () => 1,
    paths: async () => success(paths),
    read: async (_id: string, path: string) => { order.push(path); setTimeout(() => order.push('other work'), 0); return failure('unreadable', path, false); },
  } as unknown as ContentFiles;
  const metadata = { package_id: 'p', entry_screen: 'a.yaml', theme: 'theme.yaml' } as unknown as PackageMetadata;
  const graph = await read_interface_graph(files, 'i', metadata, { max_document_bytes: 1000 } as Limits, {} as ComponentRegistry);
  expect(graph.ok).toBe(true);
  expect(order.slice(0, 5)).toEqual(['a.yaml', 'other work', 'b.yaml', 'other work', 'c.yaml']);
});

test('a replaced interface stops map reads before decoding stale bytes', async () => {
  let generation = 1;
  let reads = 0;
  const files = {
    generation: () => generation,
    paths: async () => success(['a.yaml', 'b.yaml']),
    read: async () => { reads++; generation++; return success(new Uint8Array()); },
  } as unknown as ContentFiles;
  const metadata = { package_id: 'p', entry_screen: 'a.yaml' } as PackageMetadata;
  const graph = await read_interface_graph(files, 'i', metadata, DEFAULT_LIMITS, COMPONENT_REGISTRY);
  expect(reads).toBe(1);
  expect(graph.ok ? 'unexpected success' : graph.error.code).toBe('stale_graph');
});

test('the printer map retains navigation inside repeated heater cards', async () => {
  const files = {
    generation: () => 1,
    paths: async () => success(['heaters.yaml']),
    read: async () => success(await Bun.file('examples/interface-sets/printer/heaters.yaml').bytes()),
  } as unknown as ContentFiles;
  const metadata = { package_id: 'printer', entry_screen: 'heaters.yaml' } as PackageMetadata;
  const graph = await read_interface_graph(files, 'printer', metadata, DEFAULT_LIMITS, COMPONENT_REGISTRY);
  expect(graph.ok && graph.value.edges.some(edge =>
    edge.to?.endsWith('/heater-presets.yaml') && edge.conditions.some(condition => condition.includes('machine.devices.hotend.15.id'))
  )).toBe(true);
});
