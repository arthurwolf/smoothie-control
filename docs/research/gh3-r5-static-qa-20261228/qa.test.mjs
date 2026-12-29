import test from 'node:test';
import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {allowed,bindExact} from './qa.mjs';
const manifest=JSON.parse(await readFile(new URL('./QA-INPUT.json',import.meta.url)));
const root=new URL('../',import.meta.url).pathname;
test('exact URL and method gate rejects alternate origin, query, alias, unrelated local file and POST',()=>{
 const origin='http://127.0.0.1:12345';
 assert.equal(allowed(origin+'/','GET',origin,manifest),true);
 for(const [url,method] of [['http://localhost:12345/','GET'],[origin+'/?x=1','GET'],[origin+'//','GET'],['file:///etc/passwd','GET'],['data:text/plain,other','GET'],[origin+'/','POST'],[origin+'/missing','GET'],[origin+'/x/../','GET']])
  assert.equal(allowed(url,method,origin,manifest),false);
 assert.equal(allowed(manifest.favicon,'GET',origin,manifest),true);
});
test('immutable exact bytes admitted and wrong source digest rejected without browser',async()=>{
 const altered=structuredClone(manifest);altered.files['/'].sha256='0'.repeat(64);
 await assert.rejects(bindExact(root,altered),/input digest/);
 const server=await bindExact(root,manifest);
 try{
  assert.equal((await fetch(server.origin+'/')).status,200);
  assert.equal((await fetch(server.origin+'/missing')).status,404);
  assert.equal(server.refused.length,1);
 }finally{await server.close();}
});
