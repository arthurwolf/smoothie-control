import { expect, it } from 'bun:test';
import type { RenderNode } from '@smoothie-control/contracts';
import { NodeReconciler } from '../render/node_reconciler';

it('masks a secret field and updates its type when the field becomes public', () => {
 const element = { dataset: {}, type: '', remove() {} };
 const document = { createElement: () => element } as unknown as Document;
 const surface = { children: { item: () => null }, insertBefore() {} } as unknown as HTMLElement;
 const rect = { x: 0, y: 0, width: 100, height: 40 };
 const field: RenderNode = { id: 'secret', kind: 'text_input', bounds: rect, clip: rect, style: {},
  interaction: { enabled: true, focused: false, pressed: false, busy: false, unknown: false }, a11y: { label: 'Password' }, secret: true };
 const reconciler = new NodeReconciler(document);
 reconciler.reconcile([field], surface);
 expect(element.type).toBe('password');
 reconciler.reconcile([{ ...field, secret: false }], surface);
 expect(element.type).toBe('text');
 reconciler.dispose();
});
