import { screenNotesBlock, type ScreenNotes } from '../src/model';

/** Split the review notes comment (written by tools/screen-notes) from a screen source. */
export function splitScreenNotes(source: string): { content: string; notes?: ScreenNotes } {
    const match = screenNotesBlock.exec(source);
    if (!match) return { content: source };
    const notes = Bun.YAML.parse(match[1]!.replace(/^# ?/gm, '')) as ScreenNotes;
    return { content: source.slice(0, match.index) + source.slice(match.index + match[0].length), notes };
}
