import type { RenderFrame, Result } from '@smoothie-control/contracts';
import type { DisplayPreset } from '@smoothie-control/browser-platform/displays';
import type { Screen } from './model';
import { reviewConfigs, type ReviewConfig } from './review_configs';
import { mountRuntime } from './runtime';

export interface ReviewVariant {
    readonly configs: ReviewConfig[];
    readonly error?: string;
}

/** Runtime bookkeeping varies between mounts. The scene and its interactions determine equality. */
function sceneKey(frame: RenderFrame): string {
    return JSON.stringify([frame.viewport, frame.nodes, frame.focus_id, frame.focus_color, frame.theme_tokens]);
}

/** A probe owns a temporary runtime and always retires it, including on failure or cancellation. */
async function inspectConfig(options: {
    screen: Screen;
    display: DisplayPreset;
    config: ReviewConfig;
    signal: AbortSignal;
    cache: Map<string, Promise<Result<Uint8Array>>>;
}): Promise<RenderFrame> {
    const controller = new AbortController();
    const signal = AbortSignal.any([options.signal, controller.signal, AbortSignal.timeout(10000)]);
    let diagnostic = '';
    try {
        signal.throwIfAborted();
        return await new Promise<RenderFrame>((resolve, reject) => {
            const abort = () => reject(new Error(diagnostic || 'The initial scene did not render.'));
            signal.addEventListener('abort', abort, { once: true });
            void mountRuntime({
                ...options, signal, mode: 'connected', surface: document.createElement('div'),
                report: message => { diagnostic = message; },
                onFrame: () => undefined,
                inspection: { cache: options.cache, signal: options.signal, onFrame: resolve },
            }).catch(reject);
        });
    } finally {
        controller.abort();
    }
}

const preferredFixtures: ReadonlyMap<string, string> = new Map([
    ['cnc', 'cnc-mill'],
    ['laser', 'co2-laser'],
    ['lathe', 'cnc-lathe'],
    ['plotter', 'pen-plotter'],
    ['printer', 'cartesian-printer'],
    ['marlin', 'cartesian-printer'],
    ['prusa', 'cartesian-printer'],
    ['smoothie-glcd', 'cartesian-printer'],
]);

/** Compare every fixture, putting the workspace's representative machine first for live navigation. */
export async function compareReviewConfigs(options: {
    screen: Screen;
    display: DisplayPreset;
    signal: AbortSignal;
}): Promise<ReviewVariant[]> {
    const cache = new Map<string, Promise<Result<Uint8Array>>>();
    const groups = new Map<string, ReviewVariant & { priority: number }>();
    const workspace = /^examples\/interface-sets\/([^/]+)$/.exec(options.screen.packageRoot)?.[1];
    const preferredId = workspace && preferredFixtures.get(workspace);
    const preferred = reviewConfigs.find(config => config.id === preferredId);
    const orderedConfigs = preferred
        ? [preferred, ...reviewConfigs.filter(config => config !== preferred)]
        : reviewConfigs;
    const width = 3;
    for (let start = 0; start < orderedConfigs.length; start += width) {
        options.signal.throwIfAborted();
        const configs = orderedConfigs.slice(start, start + width);
        const results = await Promise.allSettled(configs.map(config => inspectConfig({ ...options, config, cache })));
        options.signal.throwIfAborted();
        for (const [index, result] of results.entries()) {
            const config = configs[index]!;
            const key = result.status === 'fulfilled' ? sceneKey(result.value) : 'error:' + config.id;
            const existing = groups.get(key);
            if (existing) {
                existing.configs.push(config);
                continue;
            }
            // A compatible sample should be the first preview when one exists.
            const priority = result.status === 'rejected' ? 2
                : result.value.nodes.some(node => node.id === 'unavailable-reason') ? 1 : 0;
            groups.set(key, { configs: [config], priority,
                ...(result.status === 'rejected' ? { error: String(result.reason) } : {}) });
        }
    }
    // A set is always shown on its own machine first, even when that machine reports the screen unavailable.
    const rank = (group: ReviewVariant & { priority: number }): number =>
        preferred && group.configs.includes(preferred) ? -1 : group.priority;
    return [...groups.values()].sort((left, right) => rank(left) - rank(right));
}
