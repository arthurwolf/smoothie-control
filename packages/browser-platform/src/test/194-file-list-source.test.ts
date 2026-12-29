import {expect,it} from 'bun:test';
import {file_list_source} from '../content/file_list_source';
import {DEFAULT_PACKAGE_LIMITS} from '../content/source';

it('identifies a package member and byte bound when a read is refused',async()=>{
 const created=file_list_source([new File(['1234'],'oversized.yaml')],DEFAULT_PACKAGE_LIMITS);
 expect(created.ok).toBe(true);if(!created.ok)return;
 const result=await created.value.read('oversized.yaml',3,new AbortController().signal);
 expect(result).toEqual({ok:false,error:{code:'byte_limit',message:'Package file oversized.yaml (4 bytes) exceeds the requested limit (3 bytes).',retryable:false}});
});

it('keeps invalid path errors distinct from missing members after indexing',async()=>{
 const source=file_list_source([new File(['ok'],'page.yaml')],DEFAULT_PACKAGE_LIMITS);
 if(!source.ok)throw Error(source.error.message);
 const signal=new AbortController().signal;
 const invalid=await source.value.read('../page.yaml',2,signal);
 const missing=await source.value.read('Page.yaml',2,signal);
 expect(invalid.ok).toBe(false);
 expect(!invalid.ok&&invalid.error.code).not.toBe('missing_file');
 expect(!missing.ok&&missing.error.code).toBe('missing_file');
 source.value.dispose();
 const closed=await source.value.read('page.yaml',2,signal);
 expect(!closed.ok&&closed.error.code).toBe('cancelled');
});

it('validates downloaded paths and limits and returns detached bytes on each read',async()=>{
 const download={name:'page.yaml',content:new Uint8Array([9,8,7]).buffer};
 const picked=new File(['a'],'Page.yaml');
 expect(file_list_source([download,picked],DEFAULT_PACKAGE_LIMITS).ok).toBe(false);
 expect(file_list_source([download],{...DEFAULT_PACKAGE_LIMITS,max_package_bytes:2}).ok).toBe(false);
 const source=file_list_source([download],DEFAULT_PACKAGE_LIMITS);
 if(!source.ok)throw Error(source.error.message);
 const signal=new AbortController().signal;
 for(const limit of [2,Number.NaN,Infinity]){
  expect((await source.value.read(download.name,limit,signal)).ok).toBe(false);
 }
 const first=await source.value.read(download.name,3,signal);
 if(!first.ok)throw Error(first.error.message);
 first.value.fill(0);
 expect(await source.value.read(download.name,3,signal)).toEqual({ok:true,value:new Uint8Array([9,8,7])});
 const cancelled=new AbortController();
 cancelled.abort();
 expect((await source.value.read(download.name,3,cancelled.signal)).ok).toBe(false);
 source.value.dispose();
 expect((await source.value.read(download.name,3,signal)).ok).toBe(false);
});
