import { expect, it } from 'bun:test';
import { Window } from 'happy-dom';
import { DialogService } from '../platform/dialog_service';

it('suspends and restores a dialog without resolving it or losing input', async () => {
 const window = new Window();
 const document = window.document as unknown as Document;
 const service = new DialogService(document);
 let resolved = false;
 const result = service.show({ session_id: 1, request_id: 1 }, { id: 'name', text: 'Name', input: { kind: 'text' }, choices: [{ id: 'done', label: 'Done' }], cancelable: true });
 void result.then(() => { resolved = true; });
 const dialog = document.querySelector('dialog')!;
 const input = dialog.querySelector('input')!;
 input.value = 'draft';
 expect(dialog.open).toBe(true);
 service.set_suspended(true);
 await Promise.resolve();
 expect(dialog.open).toBe(false);
 expect(resolved).toBe(false);
 expect(input.value).toBe('draft');
 service.set_suspended(false);
 expect(dialog.open).toBe(true);
 expect(input.value).toBe('draft');
 dialog.querySelector('button')!.click();
 expect((await result).ok).toBe(true);
 service.dispose();
});

it('stages panel text separately from the dialog choice and survives an alarm', async () => {
 const document = new Window().document as unknown as Document;
 const service = new DialogService(document, 1, () => ({
  width: 360, height: 360, shape: 'round', scale: 1, density: 1, orientation: 'portrait',
  safe_insets: { top: 0, right: 0, bottom: 0, left: 0 },
 }));
 const result = service.show({ session_id: 1, request_id: 2 }, { id: 'name', text: 'Name', input: { kind: 'text', max_length: 2 }, choices: [{ id: 'ok', label: 'Save' }], cancelable: true });
 const field = document.querySelector('input')!;
 const tap = (label: string) => Array.from(document.querySelectorAll<HTMLButtonElement>('.entry-key')).find(key => key.textContent === label)!.click();
 field.click();
 tap('x');
 tap('Esc');
 expect(field.value).toBe('');
 field.click();
 tap('a');
 service.set_suspended(true);
 service.set_suspended(false);
 tap('123');
 tap('2');
 tap('3');
 tap('Done');
 expect(field.value).toBe('a2');
 document.querySelector<HTMLButtonElement>('dialog > button')!.click();
 expect(await result).toMatchObject({ ok: true, value: { choice: 'ok', value: 'a2' } });
 service.dispose();
});
