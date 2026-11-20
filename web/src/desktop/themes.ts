import type { BrowserSettings } from '@smoothie-control/browser-platform';
export const THEMES: readonly { id: BrowserSettings['theme']; label: string; detail: string }[] = [
 { id: 'light', label: 'Light', detail: 'Bright and neutral' },
 { id: 'material-dark', label: 'Material', detail: 'Soft dark, Google-like' },
 { id: 'cyberpunk-dark', label: 'Cyberpunk', detail: 'Neon on near-black' },
 { id: 'blueprint-dark', label: 'Blueprint', detail: 'Engineering drawing' },
];
