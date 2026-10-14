import { describe, expect, it } from 'bun:test';
import { finalize_assemblyscript } from '../assemblyscript/finalize';
import { fixture_module } from '../../packages/plugins/src/test/fixture-module';
const leb=(value:number):number[]=>{const bytes:number[]=[];do{const byte=value&127;value>>>=7;bytes.push(byte|(value?128:0));}while(value);return bytes;};
function with_table(initial=1):Uint8Array {
 const bytes=fixture_module();let at=8;
 while(at<bytes.length){const begin=at,id=bytes[at++];let length=0,shift=0,byte:number;do{byte=bytes[at++]!;length+=(byte&127)*2**shift;shift+=7;}while(byte&128);
  if(id===5){const payload=[1,0x70,0,...leb(initial)];return new Uint8Array([...bytes.subarray(0,begin),4,...leb(payload.length),...payload,...bytes.subarray(begin)]);}at+=length;
 }
 throw new Error('Fixture has no memory section');
}
describe('AssemblyScript post-link boundary',()=>{
 it('preserves a bounded module without runtime start',()=>{const bytes=fixture_module();expect(finalize_assemblyscript(bytes)).toEqual(bytes);});
 it('bounds an unbounded compiler table and remains idempotent',()=>{const result=finalize_assemblyscript(with_table());expect(WebAssembly.validate(new Uint8Array(result).buffer)).toBe(true);expect(finalize_assemblyscript(result)).toEqual(result);});
 it('rejects tables beyond the portable ceiling',()=>expect(()=>finalize_assemblyscript(with_table(4097))).toThrow());
 it('rejects output growth beyond the byte ceiling even without a start section',()=>{
  const base=with_table(),size=524288-base.length-4;
  const padded=new Uint8Array([...base,0,...leb(size),...new Uint8Array(size)]);expect(padded.length).toBe(524288);
  expect(()=>finalize_assemblyscript(padded)).toThrow('budget');
 });
 it('rejects malformed section length integers',()=>expect(()=>finalize_assemblyscript(new Uint8Array([0,97,115,109,1,0,0,0,0,255,255,255,255,255]))).toThrow());
 it('rejects a start function without the required guarded exports',()=>expect(()=>finalize_assemblyscript(new Uint8Array([0,97,115,109,1,0,0,0,8,1,0]))).toThrow());
});
