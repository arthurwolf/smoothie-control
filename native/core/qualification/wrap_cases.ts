// Ours
import type { JsonValue } from '../../../packages/contracts/src/index.ts';
import type { ParityCase } from './component_cases.ts';
type ObjectValue = Record<string, JsonValue>;
/** Fixed geometry avoids host font-metric differences. */
const button = (id: string, layout: ObjectValue = {}): ObjectValue => ({ id, kind: 'button', layout: { width: 40, height: 20, ...layout } });
/** Common wrapping root; explicit viewports make the packing budget reproducible. */
const make_case = (name: string, children: JsonValue[], layout: ObjectValue = {}, width = 100, height = 100): ParityCase => ({
 name: `layout-wrap-${name}`, description: `Multi-line child geometry: ${name}`, viewport: { width, height },
 screen: { schema_version: '0.1', id: `wrap_${name.replaceAll('-', '_')}`, root: { id: 'root', kind: 'container', layout: { direction: 'row', wrap: true, gap: 4, ...layout }, children } },
});
const three = (): JsonValue[] => [button('a'), button('b'), button('c')];
export const WRAP_CASES: readonly ParityCase[] = [
 make_case('empty', []),
 make_case('single', [button('a')]),
 // Literal boundary: b=(52,0,48,20); adding 1/64 puts b at y=24.
 make_case('exact-fit', [button('a', { width: 48 }), button('b', { width: 48 })]),
 make_case('over-boundary', [button('a', { width: 48 }), button('b', { width: 48.015625 })]),
 make_case('oversized', [button('a', { width: 140, min_width: 120 }), button('b')]),
 make_case('clamped-basis', [button('a', { basis: 90, max_width: 40 }), button('b', { basis: 90, max_width: 40 })]),
 make_case('percentage-grow', [button('a', { width: { percent: 40 }, grow: 1 }), button('b', { width: { percent: 40 }, grow: 1 }), button('c', { grow: 1 })]),
 make_case('bounded-grow', [button('a', { grow: 1, max_width: 44 }), button('b', { grow: 1 }), button('c', { min_width: 60, grow: 1 })]),
 make_case('aspect-grow', [button('a', { height: 'auto', grow: 1, aspect_ratio: 2 }), button('b', { width: 80 })]),
 make_case('columns', [button('a', { width: 20, height: 40 }), button('b', { width: 30, height: 40 }), button('c', { width: 20, height: 40 })], { direction: 'column', align: 'center', justify: 'end' }),
 make_case('nested', [{ id: 'group', kind: 'container', layout: { direction: 'row', wrap: true, max_width: 84, gap: 4 }, children: three() }, button('after')], { direction: 'column', wrap: false, align: 'start' }, 200, 140),
 make_case('allocated-nested', [{ id: 'group', kind: 'container', layout: { direction: 'row', wrap: true, width: 160, height: 60, gap: 4 }, children: three() }], {}, 84, 100),
 make_case('nested-shrink-cross', [{ id: 'group', kind: 'container', layout: { direction: 'row', wrap: true, width: 140, gap: 4 }, children: three() }, button('after')]),
 make_case('viewport-wide', three(), {}, 128),
 make_case('viewport-narrow', three(), {}, 40),
 { ...make_case('visibility', [{ ...button('toggle'), events: { activate: [{ kind: 'set_state', scope: 'screen', key: 'shown', value: false }] } }, { ...button('a'), visible_when: 'screen.shown' }, button('b')]), screen: { ...make_case('visibility', [{ ...button('toggle'), events: { activate: [{ kind: 'set_state', scope: 'screen', key: 'shown', value: false }] } }, { ...button('a'), visible_when: 'screen.shown' }, button('b')]).screen, state_defaults: { shown: true } }, steps: [{ label: 'hide middle child and reform lines', tap: 'toggle' }] },
 { ...make_case('scroll', [...three(), button('d'), button('e')], { overflow: 'scroll' }, 84, 30), steps: [ { label: 'scroll beyond end clamps to content', events: [{ kind: 'scroll', source: 'pointer', timestamp: 0, repeat: false, node_id: 'root', dx: 0, dy: 1000 }] }, { label: 'scroll back to start', events: [{ kind: 'scroll', source: 'pointer', timestamp: 0, repeat: false, node_id: 'root', dx: 0, dy: -1000 }] } ] },
 { ...make_case('round', [button('a', { width: 60 }), button('b', { width: 60 }), button('c', { width: 60 })], {}, 200, 200), viewport: { width: 200, height: 200, shape: 'round' } },
 { ...make_case('round-outer-circle', [button('a', { width: 90 }), button('b', { width: 90 }), button('c', { width: 90 })], { outer_circle: true }, 200, 200), viewport: { width: 200, height: 200, shape: 'round' } },
 { ...make_case('round-chord-nested', [{ id: 'group', kind: 'container', layout: { direction: 'row', wrap: true, gap: 4, width: 200, height: 60 }, children: three() }], { direction: 'column', wrap: false }, 200, 200), viewport: { width: 200, height: 200, shape: 'round' } },
 { ...make_case('scroll-both-axes', [button('a', { width: 140, height: 30, shrink: 0 }), button('b', { width: 140, height: 30, shrink: 0 })], { overflow: 'scroll' }, 100, 30), steps: [{ label: 'clamp horizontal and vertical offsets', events: [{ kind: 'scroll', source: 'pointer', timestamp: 0, repeat: false, node_id: 'root', dx: 1000, dy: 1000 }] }] },
 { ...make_case('text-allocation', [{ id: 'text', kind: 'text', text: '12345678901234567890123456789012', wrap: 'char', layout: { width: 140 } }, button('after')]), measurement: 'wrapped_cells' },
 { ...make_case('round-safe-square', three(), {}, 200, 200), viewport: { width: 200, height: 200, shape: 'round', round_layout: { kind: 'safe_square' } } },
 { ...make_case('text-percent-max', [{ id: 'text', kind: 'text', text: '12345678901234567890123456789012', wrap: 'char', layout: { width: 140, max_width: { percent: 50 } } }, button('after', { width: 80 })], {}, 100, 200), measurement: 'wrapped_cells' },
 { ...make_case('column-text-min', [{ id: 'text', kind: 'text', text: '1234567890123456789012345678', wrap: 'char', layout: { min_width: 120 } }], { direction: 'column' }), measurement: 'wrapped_cells' },
 make_case('margins-padding', three(), { padding: 4, gap: 4 }, 100, 100),
 make_case('absolute-excluded', [button('a'), { ...button('pin'), layout: { position: 'absolute', right: 0, top: 0, width: 90, height: 90 } }, button('b')]),
];
