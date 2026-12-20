// External
import { describe, expect, it } from 'bun:test';
// Ours
import { Driver, frame, screen } from './runtime_helpers.ts';

describe('request notification lifecycle', () => {
 it('should schedule and damage the last notification after an offline request is rejected', () => {
  // The fake response is delivered to the isolated runtime only: no transport or machine exists.
  const driver = new Driver({ request_toasts: true });
  try {
   driver.load(screen('toast-fixture', [
    { id: 'apply', kind: 'button', text: 'Apply', events: { activate: [
     { kind: 'machine_request', intent: { kind: 'set_output', output_id: 'heater', unit: 'celsius', value: 185 } },
    ] } },
   ], { initial_focus: 'apply' }));
   const submitted = driver.send({ kind: 'input', event: { kind: 'activate', source: 'button', timestamp: driver.now + 1, repeat: false } });
   const request = submitted.find(effect => effect.kind === 'machine_request');
   if (!request || request.kind !== 'machine_request') throw new Error('Missing isolated request');
   const shown = frame(submitted);
   const toast = shown.nodes.find(node => node.id === '~toast.0.box');
   expect(toast).toBeDefined();
   if (!toast) throw new Error('Missing notification box');
   const rejected = driver.send({ kind: 'machine_completed', key: request.key, delivery_state: 'not_sent', result: { ok: false, error: { code: 'offline', message: 'Fixture rejects request', retryable: false } } });
   expect(frame(rejected).nodes.some(node => node.id === '~toast.0.box')).toBe(true);
   expect(driver.runtime.get_snapshot().next_deadline_ms).toBeDefined();
   const fading = frame(driver.send({ kind: 'tick' }, 125));
   const fadedBox = fading.nodes.find(node => node.id === '~toast.0.box');
   expect(fadedBox?.style.opacity).toBeLessThan(toast.style.opacity!);
   expect(fadedBox?.interaction.enabled).toBe(false);
   const removed = frame(driver.send({ kind: 'tick' }, 125));
   expect(removed.nodes.some(node => node.id.startsWith('~toast.'))).toBe(false);
   expect(removed.dirty_regions.some(rect => rect.x <= toast.bounds.x && rect.y <= toast.bounds.y && rect.x + rect.width >= toast.bounds.x + toast.bounds.width && rect.y + rect.height >= toast.bounds.y + toast.bounds.height)).toBe(true);
   expect(driver.runtime.get_snapshot().next_deadline_ms).toBeUndefined();
   expect(driver.send({ kind: 'tick' }, 1000).some(effect => effect.kind === 'render')).toBe(false);
  } finally { driver.runtime.dispose(); }
 });
});
