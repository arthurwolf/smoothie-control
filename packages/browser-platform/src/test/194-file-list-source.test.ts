import {expect,it} from 'bun:test';
import {file_list_source} from '../content/file_list_source';
import {DEFAULT_PACKAGE_LIMITS} from '../content/source';

it('identifies a package member and byte bound when a read is refused',async()=>{
 const created=file_list_source([new File(['1234'],'oversized.yaml')],DEFAULT_PACKAGE_LIMITS);
 expect(created.ok).toBe(true);if(!created.ok)return;
 const result=await created.value.read('oversized.yaml',3,new AbortController().signal);
 expect(result).toEqual({ok:false,error:{code:'byte_limit',message:'Package file oversized.yaml (4 bytes) exceeds the requested limit (3 bytes).',retryable:false}});
});
