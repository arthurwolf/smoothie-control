import type { BrowserSettings } from '@smoothie-control/browser-platform';
export const THEMES: readonly { id: BrowserSettings['theme']; label: string; detail: string }[] = [
 { id: 'light', label: 'Light', detail: 'Bright and neutral' },
 { id: 'material-dark', label: 'Material', detail: 'Soft dark, Google-like' },
 { id: 'cyberpunk-dark', label: 'Cyberpunk', detail: 'Neon on near-black' },
 { id: 'blueprint-dark', label: 'Blueprint', detail: 'Engineering drawing' },
 { id: 'retro', label: 'Retro', detail: 'Bevelled grey, 1990s desktop' },
 { id: 'roobot', label: 'Roobot', detail: 'Rounded tonal, Android-like' },
 { id: 'roobot-dark', label: 'Roobot dark', detail: 'Rounded tonal, Android-like dark' },
 { id: 'botify', label: 'Botify', detail: 'Vuetify-like, raised with shadows' },
  { id: 'verre', label: 'Verre', detail: 'Frosted glass over a colour gradient' },
  { id: 'vector-defense', label: 'Vector Defense', detail: 'Sci-fi head-up display' },
];
