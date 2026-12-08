import type { PreviewDimensions } from './review_displays';

export const verdictLabels = { good: 'Good', bad: 'Bad', later: 'Review later' } as const;
export type Verdict = keyof typeof verdictLabels;
export type ReviewStatus = Verdict | 'pending';
export type PreviewMode = 'connected' | 'disconnected';
export const previewModeLabels: Record<PreviewMode, string> = { connected: 'Connected sample', disconnected: 'Disconnected' };

/** The review notes comment written by tools/screen-notes; not part of a screen's reviewed version. */
export const screenNotesBlock = /# --- screen notes ---\n((?:#.*\n)*?)# --- end screen notes ---\n/;

export interface ScreenNotes {
    description: string;
    paths: string[];
}

export interface Screen {
    notes?: ScreenNotes;
    path: string;
    sourcePath?: string;
    route: string;
    packageRoot: string;
    title: string;
    sha256: string;
    arguments: Record<string, string>;
    presets: string[];
}

export interface ReviewEvent {
    id: string;
    path: string;
    sourcePath?: string;
    preset: string;
    sha256: string;
    commit: string;
    at: string;
    verdict?: Verdict;
    scope?: 'screen' | 'cross-screen';
    visibleRoute?: string;
    previewMode?: PreviewMode;
    sampleId?: string;
    dimensions?: PreviewDimensions;
    note?: string;
    image?: string;
    drawing?: string;
}

export type ReviewInput = Pick<ReviewEvent, 'path' | 'preset' | 'sha256' | 'verdict' | 'scope' | 'visibleRoute' | 'previewMode' | 'sampleId' | 'dimensions' | 'note' | 'drawing' | 'image'>;
