import { expect, test } from 'bun:test';
import vm from 'node:vm';
import { readFileSync } from 'node:fs';

/** Exercise the real scroll geometry without depending on browser scrollIntoView. */
function api() {
 const context = { window: { AdvancedInput: { Demo: class {}, element() {} }, RefinementFit: {} } };
 vm.runInNewContext(readFileSync(import.meta.dir + '/scroll.js', 'utf8'), context);
 return (context.window as typeof context.window & { AdaptiveScroll: { reveal: (viewport: unknown, item: unknown) => void; key: (demo: unknown) => string } }).AdaptiveScroll;
}
test('physical focus reveals an offscreen row without scrolling its page or another region', () => {
 const viewport = { scrollTop: 40, scrollLeft: 0, clientTop: 1, clientLeft: 1, clientHeight: 100, clientWidth: 200, getBoundingClientRect: () => ({ top: 10, left: 10 }) };
 const item = { getBoundingClientRect: () => ({ top: 150, bottom: 194, left: 11, right: 211 }) };
 api().reveal(viewport, item);
 expect(viewport.scrollTop).toBe(123);
 expect(viewport.scrollLeft).toBe(0);
});
test('focus already fully visible leaves the list position unchanged', () => {
 const viewport = { scrollTop: 40, scrollLeft: 7, clientTop: 0, clientLeft: 0, clientHeight: 100, clientWidth: 200, getBoundingClientRect: () => ({ top: 10, left: 10 }) };
 api().reveal(viewport, { getBoundingClientRect: () => ({ top: 25, bottom: 70, left: 20, right: 190 }) });
 expect(viewport.scrollTop).toBe(40); expect(viewport.scrollLeft).toBe(7);
});
test('focus before the viewport scrolls back to reveal the complete row', () => {
 const viewport = { scrollTop: 90, scrollLeft: 0, clientTop: 0, clientLeft: 0, clientHeight: 100, clientWidth: 200, getBoundingClientRect: () => ({ top: 10, left: 10 }) };
 api().reveal(viewport, { getBoundingClientRect: () => ({ top: -20, bottom: 24, left: 10, right: 200 }) });
 expect(viewport.scrollTop).toBe(60);
});
test('list position belongs to the specific settings section and pin destination', () => {
 const key = api().key;
 const demo = { state: { screen: 'config-section', section: 'uart console', pin: { connector: 'J12' } } };
 const first = key(demo); demo.state.section = 'network'; expect(key(demo)).not.toBe(first);
 demo.state.section = 'uart console'; demo.state.pin.connector = 'J24'; expect(key(demo)).not.toBe(first);
});
