import type { InputEvent, Result } from '@smoothie-control/contracts';

/** The kind of input used last: touch and mouse need no focus ring, every other control does. */
export type InputModality = 'pointer' | 'keys';

/** Record which kind of input an accepted event came from. Platform focus changes keep the current one. */
export function note_modality(surface: HTMLElement, event: InputEvent): void {
 if (event.source === 'platform') return;
 const modality: InputModality = event.source === 'touch' || event.source === 'pointer' ? 'pointer' : 'keys';
 if (surface.dataset.modality !== modality) surface.dataset.modality = modality;
}

/**
 * Follow keys pressed outside the panel too, so tabbing into it shows where the focus is.
 *
 * A panel that receives keyboard focus while no control owns it selects its first control;
 * otherwise the first Tab press would appear to do nothing.
 */
export function bind_modality(input: {
 surface: HTMLElement;
 has_focus: () => boolean;
 now_ms: () => number;
 emit: (event: InputEvent) => Result<void>;
}): () => void {
 const { surface } = input;
 const document = surface.ownerDocument;
 const set = (modality: InputModality): void => { if (surface.dataset.modality !== modality) surface.dataset.modality = modality; };
 // Focus arrives from the page body without a related element, so the Tab press itself marks an entry by keyboard.
 let tabbing = false;
 const keys = (event: KeyboardEvent): void => {
  if (event.ctrlKey || event.metaKey || event.altKey) return;
  tabbing = event.key === 'Tab';
  set('keys');
 };
 const released = (): void => { tabbing = false; };
 const pointer = (): void => { tabbing = false; set('pointer'); };
 const entered = (event: FocusEvent): void => {
  const inside = event.relatedTarget instanceof Node && surface.contains(event.relatedTarget);
  if (event.target !== surface || inside || !tabbing || input.has_focus()) return;
  input.emit({ kind: 'focus_next', source: 'keyboard', timestamp: input.now_ms(), repeat: false });
 };

 document.addEventListener('keydown', keys, true);
 document.addEventListener('keyup', released, true);
 document.addEventListener('pointerdown', pointer, true);
 surface.addEventListener('focusin', entered);

 return () => {
  document.removeEventListener('keydown', keys, true);
  document.removeEventListener('keyup', released, true);
  document.removeEventListener('pointerdown', pointer, true);
  surface.removeEventListener('focusin', entered);
 };
}
