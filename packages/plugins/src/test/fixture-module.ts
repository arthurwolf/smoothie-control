/** Synthetic ABI guest fixture: no screen, machine transport or product telemetry. */
export function fixture_module(options: { start?: boolean; memory_max?: number; trap_init?: boolean; loop_init?: boolean } = {}): Uint8Array {
  const u32 = (value: number): number[] => { const output: number[] = []; do { let part = value & 127; value >>>= 7; if (value) part |= 128; output.push(part); } while (value); return output; };
  const name = (value: string): number[] => { const data = Array.from(new TextEncoder().encode(value)); return [...u32(data.length), ...data]; };
  const section = (id: number, data: number[]): number[] => [id, ...u32(data.length), ...data];
  const types: [number[],number[]][] = [[[], [127]], [[127], [127]], [[127, 127], []], [[127, 127], [127]]];
  const type_section = section(1, [4, ...types.flatMap(([parameters, results]) => [96, parameters.length, ...parameters, results.length, ...results])]);
  const functions = section(3, [6, 0, 1, 2, 3, 3, 0]);
  const memory = section(5, [1, 1, 1, ...u32(options.memory_max ?? 2)]);
  const exports = section(7, [7, ...name('memory'), 2, 0, ...['sc_abi_version', 'sc_alloc', 'sc_free', 'sc_init', 'sc_on_event', 'sc_shutdown'].flatMap((value, index) => [...name(value), 0, index])]);
  const bodies = [[0, 65, 1, 11], [0, 65, 32, 11], [0, 11], options.loop_init ? [0, 3, 64, 12, 0, 11, 65, 0, 11] : options.trap_init ? [0, 0, 11] : [0, 65, 0, 11], [0, 65, 0, 11], [0, 65, 0, 11]];
  const code = section(10, [6, ...bodies.flatMap(body => [...u32(body.length), ...body])]);
  return new Uint8Array([0, 97, 115, 109, 1, 0, 0, 0, ...type_section, ...functions, ...memory, ...exports, ...(options.start ? section(8, [2]) : []), ...code]);
}
