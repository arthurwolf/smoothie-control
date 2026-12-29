import test from 'node:test';
import assert from 'node:assert/strict';
import {readFile,mkdtemp,mkdir,chmod,symlink,writeFile} from 'node:fs/promises';
import path from 'node:path';
import {allowed,bindExact,verifyCaptureDirectory,pngProof,saveVerifiedViewport} from './qa-screenshot-r2.mjs';
const manifest=JSON.parse(await readFile(new URL('./QA-INPUT.json',import.meta.url)));
const root=new URL('../',import.meta.url).pathname;
const scratch=process.env.GH3_SYNTHETIC_QA_ROOT;
assert.ok(scratch&&scratch.startsWith('/media/arthur/tmp/iris-gh3-synthetic-'));
await readFile(path.join(scratch,'.scratch-reaper'));
test('strict prior URL/method gate unchanged',()=>{
 const origin='http://127.0.0.1:12345';
 assert.equal(allowed(origin+'/','GET',origin,manifest),true);
 for(const [url,method] of [['http://localhost:12345/','GET'],[origin+'/?x=1','GET'],[origin+'//','GET'],['file:///etc/passwd','GET'],['data:text/plain,other','GET'],[origin+'/','POST'],[origin+'/missing','GET'],[origin+'/x/../','GET']])
  assert.equal(allowed(url,method,origin,manifest),false);
 assert.equal(allowed(manifest.favicon,'GET',origin,manifest),true);
});
test('exact prior page bytes and routing unchanged',async()=>{
 const altered=structuredClone(manifest);altered.files['/'].sha256='0'.repeat(64);
 await assert.rejects(bindExact(root,altered),/input digest/);
 const server=await bindExact(root,manifest);
 try{
  assert.equal((await fetch(server.origin+'/')).status,200);
  assert.equal((await fetch(server.origin+'/missing')).status,404);
  assert.equal(server.refused.length,1);
 }finally{await server.close();}
});
const fakePngHeader=(w,h)=>{
 // Deliberately synthetic parser fixture: not an actual decoded PNG, browser or screenshot.
 const b=Buffer.alloc(45);
 Buffer.from([137,80,78,71,13,10,26,10]).copy(b);b.writeUInt32BE(13,8);b.write('IHDR',12);
 b.writeUInt32BE(w,16);b.writeUInt32BE(h,20);
 Buffer.from([0,0,0,0,73,69,78,68,174,66,96,130]).copy(b,33);
 return b;
};
test('capture metadata rejects wrong dimensions, terminal chunk and non-PNG',()=>{
 const s={width:1440,height:900};
 assert.equal(pngProof(fakePngHeader(1440,900),s,false).height,900);
 assert.equal(pngProof(fakePngHeader(1440,2000),s,true).height,2000);
 assert.throws(()=>pngProof(fakePngHeader(900,1440),s,false),/viewport dimensions/);
 assert.throws(()=>pngProof(fakePngHeader(1440,899),s,true),/viewport dimensions/);
 assert.throws(()=>pngProof(Buffer.alloc(45),s,false),/PNG header/);
 const bad=fakePngHeader(1440,900);bad[44]=0;
 assert.throws(()=>pngProof(bad,s,false),/terminal chunk/);
});
test('fresh private output required; occupied, loose mode and alias refused',async()=>{
 const d=await mkdtemp(path.join(scratch,'custody-'));const p=path.join(d,'private'),a=path.join(d,'alias');
 await mkdir(p,{mode:0o700}); await chmod(p,0o755);
 await assert.rejects(verifyCaptureDirectory(p),/owner-only/);
 await chmod(p,0o700);await symlink(p,a);
 await assert.rejects(verifyCaptureDirectory(a),/owner-only/);
 await verifyCaptureDirectory(p);
 await writeFile(path.join(p,'previous.txt'),'synthetic test');
 await assert.rejects(verifyCaptureDirectory(p),/not empty/);
});
test('synthetic Page records viewport and full-page capture calls and rejects second write',async()=>{
 const d=await mkdtemp(path.join(scratch,'synthetic-only-'));const custody=await verifyCaptureDirectory(d);
 const size={width:390,height:844},calls=[];
 const page={evaluate:async()=>{},viewportSize:()=>size,screenshot:async options=>{
  calls.push(options);return fakePngHeader(size.width,options.fullPage?2048:size.height);
 }};
 const rows=await saveVerifiedViewport(page,custody,size);
 assert.deepEqual(calls.map(x=>[x.type,x.scale,x.fullPage,x.timeout]),[['png','css',false,10000],['png','css',true,10000]]);
 assert.deepEqual(rows.map(x=>[x.filename,x.height]),[['mobile-390x844-viewport.png',844],['mobile-390x844-full.png',2048]]);
 await assert.rejects(saveVerifiedViewport(page,custody,size),/EEXIST/);
});
