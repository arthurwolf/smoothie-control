import { finalize_assemblyscript } from '../assemblyscript/finalize';
const [input, output] = Bun.argv.slice(2);
if (!input || !output) throw new Error('input and output required');
await Bun.write(output, finalize_assemblyscript(new Uint8Array(await Bun.file(input).arrayBuffer())));
