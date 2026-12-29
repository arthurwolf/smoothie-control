// Exact actual historical records plus adverse parser mutations, never a mock page/browser.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {validateSandboxText,validateCdpRows,forbiddenSandboxFlags} from './qa-local-sandbox.mjs';
const path='/media/arthur/build/iris-printer-spool-r10';
const read=(name,sha)=>{const b=fs.readFileSync(path+'/'+name);assert.equal(createHash('sha256').update(b).digest('hex'),sha);return JSON.parse(b);};
const good=read('rehearsal-output/browser-sandbox.json','11b2a4435152730e50e5fc2af6d3328af3c8d336e1cce13966df3e7bf36cb4ff').sandbox;
assert.equal(validateSandboxText(good)['Layer 1 Sandbox'],'SUID');
let rejected=0;
for(const v of [good.replace('PID namespaces\tYes','PID namespaces\tNo'),good.replace('Seccomp-BPF sandbox\tYes','Seccomp-BPF sandbox\tNo'),good.replace('Layer 1 Sandbox\tSUID','Layer 1 Sandbox\tNone'),good.replace('Network namespaces\tYes','Network namespaces\tYes\nNetwork namespaces\tNo'),good.replace('Layer 1 Sandbox\tSUID','Layer 1 Sandbox SUID'),good+'\nNot adequately sandboxed.', 'You are adequately sandboxed.']){
 assert.throws(()=>validateSandboxText(v));rejected++;
}
const before=read('actual/cdp-before.json','03bc492801a6f31408f1963bd8fc9f93f2630679f4d9b599c38a5fbbaf0e9185');
const after=read('actual/cdp-after-chapter.json','afa63af162e4046df5ed668d7a1d725531c9c5e945e6679f2a035741741d0ff0');
validateCdpRows(before);
validateCdpRows(after,true);
for(const rows of [before,after.map((x,i)=>i===0?{...x,type:'unknown.mojom.Service'}:x),[...after,after[0]]]){
 assert.throws(()=>validateCdpRows(rows,true));rejected++;
}
assert.deepEqual(forbiddenSandboxFlags(['--headless','--disable-gpu-sandbox','--disable-gpu-sandbox=1']),['--disable-gpu-sandbox','--disable-gpu-sandbox=1']);
console.log('Actual historical sandbox/process positive readback, '+rejected+' adverse exact-record mutations, GPU flag PASS. No browser or mock page.');
