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
