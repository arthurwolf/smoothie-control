import { describe, it, expect } from 'bun:test';
import { fixture_module } from './fixture-module';
import { inspect_module } from '../abi/module';
import { DEFAULT_BUDGETS } from '../limits';
describe('module admission', () => {
  it('should admit an engine-valid bounded ABI module', () => {
    const bytes = fixture_module(); expect(WebAssembly.validate(new Uint8Array(bytes).buffer)).toBe(true);
    expect(inspect_module(bytes, { ...DEFAULT_BUDGETS }).ok).toBe(true);
  });
  it('should reject automatic start before execution', () => expect(inspect_module(fixture_module({ start: true }), { ...DEFAULT_BUDGETS }).ok).toBe(false));
  it('should reject memory above the declared ceiling', () => expect(inspect_module(fixture_module({ memory_max: 33 }), { ...DEFAULT_BUDGETS }).ok).toBe(false));
  it('should reject truncated input at every byte boundary', () => {
    const bytes = fixture_module();
    for (let length = 0; length < bytes.length; length++) expect(inspect_module(bytes.subarray(0, length), { ...DEFAULT_BUDGETS }).ok).toBe(false);
  });
});
