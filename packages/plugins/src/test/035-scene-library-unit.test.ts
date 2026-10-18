import { describe, expect, it } from 'bun:test';
import { COMPONENT_REGISTRY, EMPTY_REGISTRY, type CoreEffect, type PluginEffect, type ScreenDefinition } from '@smoothie-control/contracts';
import { route_operation, type OperationScope } from '../operations';
import { scene_preflight } from '../scene_bridge';
import { DEFAULT_BUDGETS } from '../limits';
import { Driver, frame, screen } from '../../../core/src/test/runtime_helpers';
const key = { session_id: 5, request_id: 1 };
const scope = (): OperationScope => ({ session_id: 5, plugin_id: 'fixture', package_revision: 'revision', package_id: 'package', dialogs: new Set(), scene_revision: 0 });
const library_screen = { schema_version: '0.1', id: 'plugin-scene', root: { id: 'root', kind: 'container', children: [{ id: 'count', kind: 'badge', value: '3' }] } };
const route = (value: unknown, registry?: typeof COMPONENT_REGISTRY) => route_operation({ abi_version: 1, request_id: 0, operation: 'scene.present', payload: { screen: value } } as never, key, scope(), { ...DEFAULT_BUDGETS }, registry);
describe('plugin scenes with library components', () => {
  it('should accept library kinds by default and reject them when the registry is empty', () => {
    expect(scene_preflight(library_screen as never, { ...DEFAULT_BUDGETS }).ok).toBe(true);
    const empty = scene_preflight(library_screen as never, { ...DEFAULT_BUDGETS }, EMPTY_REGISTRY);
    expect(empty.ok).toBe(false);
  });
  it('should keep the authored scene so the core can expand it exactly once', () => {
    const routed = route(library_screen);
    expect(routed.ok).toBe(true);
    if (!routed.ok) return;
    const effect = routed.value.effects[0] as Extract<PluginEffect, { kind: 'scene_changed' }>;
    expect(effect.kind).toBe('scene_changed');
    expect(JSON.stringify(effect.screen)).toBe(JSON.stringify(library_screen));
  });
  it('should expand the preflighted scene when the core holds the same registry', () => {
    const routed = route(library_screen);
    if (!routed.ok) throw new Error(routed.error.message);
    const effect = routed.value.effects[0] as Extract<PluginEffect, { kind: 'scene_changed' }>;
    const driver = new Driver({ registry: COMPONENT_REGISTRY });
    driver.load(screen('owner'));
    const effects: readonly CoreEffect[] = driver.send({ kind: 'plugin_scene', session_id: 5, screen: effect.screen as ScreenDefinition, scene_revision: 1 });
    const rendered = frame(effects);
    expect(rendered.nodes.some(node => node.id.startsWith('count.'))).toBe(true);
    expect(effects.some(item => item.kind === 'diagnostic')).toBe(false);
  });
});
