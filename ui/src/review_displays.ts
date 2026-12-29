import { DISPLAY_PRESETS, type DisplayPreset } from '@smoothie-control/browser-platform/displays';

export interface PreviewDimensions {
    width: number;
    height: number;
}

export interface ReviewDisplay extends DisplayPreset {
    widthRange?: readonly [number, number];
    heightRange?: readonly [number, number];
    legacy: readonly string[];
}

const group = 'Review layouts';
export const REVIEW_DISPLAYS: readonly ReviewDisplay[] = [
    { id: 'layout-round', label: 'Round panel', width: 360, height: 360, shape: 'round', group,
        widthRange: [320, 479], legacy: ['esp-round'] },
    { id: 'layout-micro', label: 'Micro', width: 256, height: 144, shape: 'rect', group, legacy: ['144p'] },
    { id: 'layout-narrow', label: 'Narrow compact', width: 319, height: 320, shape: 'rect', group,
        heightRange: [241, 800], legacy: ['long-bar-portrait'] },
    { id: 'layout-short', label: 'Short rectangular', width: 480, height: 220, shape: 'rect', group,
        widthRange: [320, 699], heightRange: [160, 240], legacy: [] },
    { id: 'layout-long-bar', label: 'Landscape long bar', width: 640, height: 172, shape: 'rect', group,
        legacy: ['long-bar-landscape'] },
    { id: 'layout-small-round', label: 'Small round', width: 240, height: 240, shape: 'round', group,
        widthRange: [160, 319], legacy: [] },
    { id: 'layout-panel', label: 'Standard panel', width: 480, height: 480, shape: 'rect', group,
        widthRange: [320, 699], heightRange: [241, 800], legacy: ['panel-480', 'esp-square', 'small-panel', 'vga', 'panel-portrait'] },
    { id: 'layout-workspace', label: 'Large workspace', width: 1024, height: 600, shape: 'rect', group,
        widthRange: [700, 3840], heightRange: [241, 2160], legacy: ['pi-touch', 'panel-landscape', '720p', '1080p', '1440p', '4k', 'square-720', 'square-1080', 'portrait-hd', 'wide', 'ultrawide'] },
];

/** Resolve legacy links and feedback to the corresponding review layout. */
export function reviewDisplay(id: string | null | undefined): ReviewDisplay | undefined {
    return REVIEW_DISPLAYS.find(layout => layout.id === id || (id && layout.legacy.includes(id)));
}

/** Preserve a legacy verdict only when its viewport matches the representative layout exactly. */
export function verdictLayout(id: string): string | undefined {
    const layout = reviewDisplay(id);
    if (!layout || layout.id === id) return layout?.id;
    const former = DISPLAY_PRESETS.find(display => display.id === id);
    if (former?.width === layout.width && former.height === layout.height && former.shape === layout.shape) return layout.id;
}

/** Validate slider or saved dimensions against the layout, including circular aspect ratio. */
export function validDimensions(layout: ReviewDisplay, dimensions: PreviewDimensions): boolean {
    const { width, height } = dimensions;
    const inRange = (value: number, base: number, range?: readonly [number, number]): boolean =>
        Number.isInteger(value) && (range ? value >= range[0] && value <= range[1] : value === base);
    return inRange(width, layout.width, layout.widthRange) && (layout.shape === 'round'
        ? width === height : inRange(height, layout.height, layout.heightRange));
}
