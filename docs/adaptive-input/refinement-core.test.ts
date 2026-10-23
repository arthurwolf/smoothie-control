import { expect, test } from 'bun:test';
import { readFileSync } from 'node:fs';

(globalThis as any).window = globalThis;
class FakeElement {
  children: FakeElement[] = [];
  style: Record<string, string> = {};
  classList = { add() {}, contains: () => false };
  append(...children: FakeElement[]) { this.children.push(...children); }
  setAttribute() {}
}
(globalThis as any).document = { createElement: () => new FakeElement() };
await import('./advanced.js');
await import('./refinement-french-data.js');
await import('./refinement-core.js');

const { Demo } = (globalThis as any).AdvancedInput;
const refinement = (globalThis as any).InputRefinement;

function demo(kind: string, state: Record<string, any> = {}) {
  const value = Object.create(Demo.prototype);
  value.kind = kind;
  value.root = { dataset: { refinement: 'true' }, querySelector: () => ({ value: '8' }) };
  value.state = { screen: kind, draft: '', command: 'G1', axes: {}, config: {}, ...state };
  value.title = { textContent: '' };
  value.output = { textContent: '' };
  value.help = { textContent: '' };
  value.body = { classList: { add() {} } };
  value.nav = {};
  value.actions = {};
  value.buttons = [];
  value.render = () => {};
  value.button = function (label: string, action: () => void) {
    const button = { label, action };
    this.buttons.push(button);
    return button;
  };
  value.cancel = () => { value.state.cancelled = true; };
  return value;
}

test('G-code review requests resolve directly into a local ready draft', () => {
  const value = demo('gcode', { command: 'G1', axes: { X: 12, Y: -3.5 }, feed: 800 });
  value.go('review');
  expect(value.state.screen).toBe('gcode-ready');
  expect(value.state.raw_command).toBe('G1 X12 Y-3.5 F800');

  let selected: number | undefined;
  value.state.draft = '42';
  value.state.number_return = (number: number) => { selected = number; };
  value.go('review');
  expect(selected).toBe(42);
  expect(value.state.screen).toBe('gcode-ready');
  expect(value.state.number_return).toBeNull();
});

test('raw G-code text becomes the ready line without rendering an intermediate review screen', () => {
  const value = demo('gcode', { screen: 'text', draft: 'G91' });
  value.state.text_return = (text: string) => {
    value.state.review_text = text;
    value.go('review');
  };
  value.go('review');
  expect(value.state.screen).toBe('gcode-ready');
  expect(value.state.raw_command).toBe('G91');
});

test('G-code presets and custom keypad apply immediately without a review screen', () => {
  const value = demo('gcode', { screen: 'presets', draft: '2' });
  value.presets();
  expect(value.buttons.map((button: any) => button.label)).toEqual(['2', '0', '1', '10', '100', 'Custom', 'Cancel']);
  let accepted: number | undefined;
  value.state.number_return = (number: number) => { accepted = number; };
  value.buttons.find((button: any) => button.label === '10').action();
  expect(accepted).toBe(10);
  expect(value.state.screen).toBe('presets');

  value.state.screen = 'keypad';
  value.state.draft = '4';
  value.state.number_return = (number: number) => { accepted = number; };
  value.buttons = [];
  value.keypad();
  value.buttons.find((button: any) => button.label === '2').action();
  expect(value.state.draft).toBe('42');
  value.buttons.find((button: any) => button.label === 'Apply value').action();
  expect(accepted).toBe(42);
  expect(value.state.screen).toBe('keypad');
});

test('French completion is opt-in data lookup, limited to the current lowercase word', () => {
  const model = (globalThis as any).RefinementFrench;
  expect(model.manifest.words).toBe(45587);
  expect(refinement.french_matches('jardin-lun').length).toBeGreaterThan(0);
  expect(refinement.french_matches('jardin-lun').every((word: string) => word.startsWith('lun'))).toBe(true);
  expect(refinement.french_matches('lune ')).toEqual([]);
  expect(refinement.french_matches('Lune')).toEqual([]);
  expect(refinement.french_context('Lune')).toEqual({ prefix: 'Lune', start: 0 });
  expect(refinement.french_matches('')).toEqual([]);
  const context = refinement.french_context('un-mot');
  expect(context).toEqual({ prefix: 'mot', start: 3 });

  const text = model.words.split(' ');
  expect(text).toHaveLength(45587);
  expect(text.every((word: string, index: number) => index === 0 || text[index - 1] < word)).toBe(true);
  expect(text.every((word: string) => /^[a-z]{2,24}$/.test(word))).toBe(true);
  expect(model.manifest.isp_pool_verified).toBe(false);
});

test('French keyboard hides suggestions until enabled and offers an all-character fallback', () => {
  const value = demo('wifi', { screen: 'wifi', draft: 'jardin-lun', french_words: true, show: false });
  value.size = 480;
  value.body = new FakeElement();
  value.keyboard();
  expect(value.buttons.map((button: any) => button.label)).not.toContain('lunaire');
  expect(value.buttons.find((button: any) => button.label === 'Show')).toBeDefined();
  value.buttons.find((button: any) => button.label === 'Show').action();
  expect(value.state.show).toBe(true);
  value.buttons = [];
  value.body = new FakeElement();
  value.keyboard();
  expect(value.buttons.map((button: any) => button.label)).toContain('lunaire');

  value.buttons.find((button: any) => button.label === 'All characters').action();
  expect(value.state.french_words).toBe(false);
  expect(value.state.style).toBeNull();
  expect(value.state.draft).toBe('jardin-lun');
});

test('password entry sources contain no persistence or network API calls', () => {
  for (const name of ['advanced.js', 'refinement-core.js']) {
    const source = readFileSync(new URL('./' + name, import.meta.url), 'utf8');
    expect(source).not.toMatch(/\b(?:localStorage|sessionStorage|indexedDB|fetch|XMLHttpRequest|WebSocket|sendBeacon)\b/);
  }
});

