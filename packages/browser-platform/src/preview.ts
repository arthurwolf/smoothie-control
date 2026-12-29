import type { ThemeTokens, ScError } from '@smoothie-control/contracts';
import type { ContentFiles } from './content/content_files';
import { AssetCache } from './render/asset_cache';
import { SceneRenderer } from './render/scene_renderer';
import { TextMeasurement } from './render/text_measurement';
import { bind_pointer } from './input/pointer_adapter';
import { bind_scroll } from './input/scroll_adapter';
import { bind_focus } from './input/focus_adapter';
import { bind_composition } from './input/composition_adapter';

interface PreviewOptions {
    surface: HTMLElement;
    theme: ThemeTokens;
    interface_id: string;
    files: Pick<ContentFiles, 'read' | 'generation'>;
    changed: () => void;
    report: (error: ScError) => void;
}

/** One isolated drawing surface. No transport, plugin engine or persistent state. */
export function create_preview_surface(options: PreviewOptions) {
    const { surface, theme, files, changed, report } = options;
    const budget = 16 * 1024 * 1024;
    const assets = new AssetCache(files, blob => createImageBitmap(blob), URL, budget, changed, report);
    const measurement = new TextMeasurement(surface.ownerDocument, theme, ref => assets.metrics_for(ref), changed, 1024, report);
    const renderer = new SceneRenderer(surface, assets, theme, report, 1024, 4096, budget, measurement);
    renderer.set_interface_id(options.interface_id);
    const release: Array<() => void> = [];
    let closed = false;
    return {
        assets, measurement, renderer,
        bind(input: Parameters<typeof bind_pointer>[0], max_text_bytes: number): void {
            if (closed || release.length) return;
            release.push(bind_focus(input));
            release.push(bind_composition({ ...input, report, max_text_bytes }));
            release.push(bind_pointer(input));
            release.push(bind_scroll(input));
        },
        dispose(): void {
            if (closed) return;
            closed = true;
            for (const unbind of release.reverse()) unbind();
            renderer.dispose();
            measurement.dispose();
            assets.dispose();
        },
    };
}

export { build_screen_ai_preview } from "./content/screen_ai_preview";
export { failure, success } from "./result";
