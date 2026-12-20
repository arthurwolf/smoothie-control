import { expect, test } from 'bun:test';
import type { ComponentRegistry, Limits, PackageMetadata } from '@smoothie-control/contracts';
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
