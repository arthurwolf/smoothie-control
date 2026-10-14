/** Source-only post-link transformation for AssemblyScript runtime initialization.
 * Removes the binary start section and runs runtime setup once at the first ABI export.
 * This is not executed by the host. Finalized output must still pass the host inspector.
 */
export function finalize_assemblyscript(input: Uint8Array): Uint8Array {
  const maximum = 524288;
  if (input.length > maximum || input.length < 8 || input.slice(0, 8).join() !== '0,97,115,109,1,0,0,0') throw new Error('Expected bounded Wasm v1 module');
  interface Section { id: number; payload: Uint8Array; }
  interface Reader { bytes: Uint8Array; at: number; }
  const read = (reader: Reader): number => {
    let value = 0;
    for (let n = 0; n < 5; n++) {
      if (reader.at >= reader.bytes.length) throw new Error('Truncated LEB');
      const byte = reader.bytes[reader.at++];
      if (byte === undefined) throw new Error('Truncated LEB byte');
      if (n === 4 && byte > 15) throw new Error('LEB overflow');
      value += (byte & 127) * 2 ** (7 * n);
      if (!(byte & 128)) return value;
    }
    throw new Error('Invalid LEB');
  };
  const append=(destination:number[],source:Iterable<number>):void=>{for(const byte of source)destination.push(byte);};
  const leb = (value: number): number[] => {
    const output: number[] = [];
    do { const byte = value & 127; value = Math.floor(value / 128); output.push(byte | (value ? 128 : 0)); } while (value);
    return output;
  };
  const name = (reader: Reader): string => {
    const size = read(reader);
    if (size > reader.bytes.length - reader.at) throw new Error('Truncated name');
    const value = new TextDecoder('utf-8', { fatal: true }).decode(reader.bytes.subarray(reader.at, reader.at + size));
    reader.at += size; return value;
  };
  const reader: Reader = { bytes: input, at: 8 }, sections: Section[] = [];
  let start: number | undefined, imported_functions = 0;
  const abi_functions = new Set<number>();
  while (reader.at < input.length) {
    const id = input[reader.at++], length = read(reader);
    if (id === undefined) throw new Error('Truncated section ID');
    if (length > input.length - reader.at) throw new Error('Truncated section');
    const payload = input.slice(reader.at, reader.at + length); reader.at += length;
    const section_reader = { bytes: payload, at: 0 };
    if (id === 8) {
      if (start !== undefined) throw new Error('Duplicate start'); start = read(section_reader);
      if (section_reader.at !== payload.length) throw new Error('Start trailing bytes'); continue;
    }
    if (id === 2) {
      const count = read(section_reader);
      for (let n = 0; n < count; n++) {
        const module = name(section_reader), field = name(section_reader), kind = payload[section_reader.at++];
        if (kind !== 0 || module !== 'smoothie_control_v1' || !['host_request','host_read_event','host_log','host_now_ms'].includes(field)) throw new Error('Undeclared AssemblyScript import; alias abort locally');
        read(section_reader); imported_functions++;
      }
    }
    if (id === 7) {
      const count = read(section_reader);
      for (let n = 0; n < count; n++) {
        const field = name(section_reader), kind = payload[section_reader.at++], index = read(section_reader);
        if (kind === 0 && ['sc_abi_version','sc_alloc','sc_init'].includes(field)) abi_functions.add(index);
      }
    }
    if(id===4){
      const tables={bytes:payload,at:0},count=read(tables),bounded:number[]=[...leb(count)];if(count>1)throw new Error('One bounded table maximum');
      for(let n=0;n<count;n++){const type=payload[tables.at++],flags=read(tables),initial=read(tables),maximum=flags===1?read(tables):initial;if(type!==0x70||flags>1||maximum<initial||maximum>4096)throw new Error('Unsupported AssemblyScript table');bounded.push(type,1);append(bounded,leb(initial));append(bounded,leb(maximum));}
      if(tables.at!==payload.length)throw new Error('Table trailing bytes');sections.push({id,payload:new Uint8Array(bounded)});continue;
    }
    sections.push({ id, payload });
  }
  if(start===undefined){const result:number[]=[];append(result,input.subarray(0,8));for(const section of sections){result.push(section.id);append(result,leb(section.payload.length));append(result,section.payload);}if(result.length>maximum)throw new Error('Finalized module exceeds module byte budget');return new Uint8Array(result);}

  if (abi_functions.size !== 3) throw new Error('Finalization requires version, allocator and initialization exports');
  if (start < imported_functions) throw new Error('Imported start function prohibited');
  let global_section = sections.find(section => section.id === 6), global_index = 0;
  if (global_section) {
    const globals = { bytes: global_section.payload, at: 0 }; global_index = read(globals);
    const updated=leb(global_index+1);append(updated,global_section.payload.subarray(globals.at));append(updated,[0x7f,1,0x41,0,0x0b]);global_section.payload=new Uint8Array(updated);
  } else {
    global_section = { id: 6, payload: new Uint8Array([1, 0x7f, 1, 0x41, 0, 0x0b]) };
    const after = sections.findIndex(section => section.id > 6 && section.id !== 12);
    sections.splice(after < 0 ? sections.length : after, 0, global_section);
  }
  const code_section = sections.find(section => section.id === 10);
  if (!code_section) throw new Error('Missing code');
  const code = { bytes: code_section.payload, at: 0 }, count = read(code), output: number[] = [...leb(count)];
  // global.get flag; i32.eqz; if; flag=1; call runtime_start; end
  const prefix = [0x23, ...leb(global_index), 0x45, 0x04, 0x40, 0x41, 1, 0x24, ...leb(global_index), 0x10, ...leb(start), 0x0b];
  for (let n = 0; n < count; n++) {
    const size = read(code);
    if (size > code.bytes.length - code.at) throw new Error('Truncated function body');
    const body = code.bytes.slice(code.at, code.at + size); code.at += size;
    if (!abi_functions.has(n + imported_functions)) { append(output,leb(body.length));append(output,body); continue; }
    const locals = { bytes: body, at: 0 }, groups = read(locals);
    for (let group = 0; group < groups; group++) { read(locals); if (locals.at >= body.length) throw new Error('Truncated local'); locals.at++; }
    append(output,leb(body.length+prefix.length));append(output,body.subarray(0,locals.at));append(output,prefix);append(output,body.subarray(locals.at));
  }
  if (code.at !== code.bytes.length) throw new Error('Code trailing bytes');
  code_section.payload = new Uint8Array(output);
  const result: number[] = [...input.subarray(0, 8)];
  for (const section of sections){result.push(section.id);append(result,leb(section.payload.length));append(result,section.payload);}
  if (result.length > maximum) throw new Error('Finalized module exceeds module byte budget');
  return new Uint8Array(result);
}
