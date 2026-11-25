// External
import { expect, test } from 'bun:test';
import { COMPONENT_REGISTRY } from '@smoothie-control/contracts';
// Ours
import { build_screen_ai_preview } from '../content/screen_ai_preview';
import { failure, success } from '../result';
import { config, required } from '../../../core/src/test/runtime_helpers';

const encode = (value: string) => new TextEncoder().encode(value);
const original = encode(`schema_version: "0.1"
id: axis
theme: themes/axis.yaml
parameters:
  axis: {values: [X, Y, Z], default: Z}
root:
  id: root
  kind: container
  children:
    - id: readout
      kind: text
      text: Axis
`);
const candidate = encode(new TextDecoder().decode(original).replace('      text: Axis', '      bindings: {text: parameters.axis}'));

test('isolated preview captures local package metadata and theme and renders the selected parameter', async () => {
    const metadata = encode('schema_version: "0.1"\npackage_id: fixture\npackage_version: "1"\nentry_screen: axis.yaml\n');
    const theme = new Uint8Array(await Bun.file('themes/light.yaml').arrayBuffer());
    const reads: string[] = [];
    const result = required(await build_screen_ai_preview({
        path: 'axis.yaml', original, candidate, arguments: { axis: 'X' },
        environment: {
            config: config(), registry: COMPONENT_REGISTRY, registry_sha256: new Uint8Array(32),
            read_local: async path => {
                reads.push(path);
                if (path === 'package.yaml') return success(metadata);
                if (path === 'themes/axis.yaml') return success(theme);
                return failure('content_missing', 'Unexpected dependency');
            },
        },
    }));
    expect(reads).toEqual(['package.yaml', 'themes/axis.yaml']);
    expect(result.dependencies).toEqual([
        { path: 'package.yaml', bytes: metadata }, { path: 'themes/axis.yaml', bytes: theme },
    ]);
    expect(result.frame.nodes.find(node => node.id === 'readout')?.text).toBe('X');
});
