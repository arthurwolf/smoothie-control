import { expect, test } from 'bun:test';
import { spawn } from 'node:child_process';
import { mkdtemp, mkdir, writeFile, rm } from 'node:fs/promises';
import { join } from 'node:path';

test('chapter figures use the full-size dialog with native keys, dismissal and focus return without rebinding catalogue buttons', async () => {
  const scratch=process.env.PANEL_IMAGE_TEST_SCRATCH || '/media/arthur/tmp/smoothie-chapter-image-test';
  await mkdir(scratch,{recursive:true});await writeFile(join(scratch,'.scratch-reaper'),'');
  const profile=await mkdtemp(join(scratch,'chrome-'));
  const chrome=spawn('chromium',['--headless=new','--no-sandbox','--disable-gpu','--remote-debugging-port=0',`--user-data-dir=${profile}`,'about:blank'],{detached:true});
  let socket;
  try {
    const browser_url=await new Promise((resolve,reject)=>{
      let output='';chrome.stderr.on('data',chunk=>{output+=chunk;const match=output.match(/DevTools listening on (ws:\/\/[^\s]+)/);if(match)resolve(match[1]);});
      chrome.once('error',reject);chrome.once('exit',code=>reject(new Error(`Chromium exited ${code} before its debugging endpoint`)));
    });
    const endpoint=new URL(browser_url);const pages=await (await fetch(`http://${endpoint.host}/json/list`)).json();
    socket=new WebSocket(pages.find(page=>page.type==='page').webSocketDebuggerUrl);
    await new Promise((resolve,reject)=>{socket.onopen=resolve;socket.onerror=reject;});
    let sequence=0;const pending=new Map();
    socket.onmessage=event=>{const reply=JSON.parse(event.data);if(pending.has(reply.id)){pending.get(reply.id)(reply);pending.delete(reply.id);}};
    const send=(method,params={})=>new Promise((resolve,reject)=>{const id=++sequence;pending.set(id,reply=>reply.error?reject(new Error(JSON.stringify(reply.error))):resolve(reply.result));socket.send(JSON.stringify({id,method,params}));});
    const evaluate=async expression=>{const result=await send('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});if(result.exceptionDetails)throw new Error(result.exceptionDetails.text);return result.result.value;};
    const source=await Bun.file(new URL('./viewer.js',import.meta.url)).text();
    const pixel='data:image/svg+xml,%3Csvg xmlns="http://www.w3.org/2000/svg" width="200" height="100"/%3E';
    const screen={interface_id:'fixture',screen_id:'home',title:'Catalogue figure',type_id:'fixture',category_id:'fixture',machine_type:'fixture',image:{src:pixel,status:'available',alt:'Catalogue source'}};
    const data={catalog:{categories:[{id:'fixture',title:'Fixture',types:[{id:'fixture',title:'Fixture',definition:'Fixture'}]}],screens:[screen]}};
    const html=`<!doctype html><body><details class="chapter" id="old-chapter" open><summary>Old chapter</summary><figure><img id="old-figure" src='${pixel}' alt="Old source figure"><figcaption>Manual page 7</figcaption></figure></details><details class="chapter" id="new-chapter" open><summary>New chapter</summary><img id="new-figure" src='${pixel}' alt="New source figure"><a href="#linked"><img id="linked-figure" src='${pixel}' alt="Existing linked figure"></a></details><div id="research-app"></div><script>window.PANEL_RESEARCH=${JSON.stringify(data)}</script><script>${source}</script>`;
    await send('Page.enable');const tree=await send('Page.getFrameTree');await send('Page.setDocumentContent',{frameId:tree.frameTree.frame.id,html});
    await evaluate(`document.getElementById('old-figure').click()`);
    expect(await evaluate(`!!document.querySelector('dialog[open]')`)).toBe(true);
    expect(await evaluate(`document.querySelector('dialog img').getAttribute('src')`)).toBe(pixel);
    await evaluate(`new Promise(resolve=>{const dialog=document.querySelector('dialog');dialog.addEventListener('close',()=>resolve(true),{once:true});dialog.querySelector('img').click();})`);
    expect(await evaluate(`!document.querySelector('dialog').open && document.activeElement.contains(document.getElementById('old-figure'))`)).toBe(true);
    for(const key of ['Enter',' ']){
      await evaluate(`document.getElementById('new-figure').closest('button').focus()`);
      await send('Input.dispatchKeyEvent',{type:'keyDown',key,code:key==='Enter'?'Enter':'Space',text:key==='Enter'?'\r':' ',windowsVirtualKeyCode:key==='Enter'?13:32});
      await send('Input.dispatchKeyEvent',{type:'keyUp',key,code:key==='Enter'?'Enter':'Space',windowsVirtualKeyCode:key==='Enter'?13:32});
      expect(await evaluate(`document.querySelector('dialog').open`)).toBe(true);
      await send('Input.dispatchKeyEvent',{type:'keyDown',key:'Escape',code:'Escape',windowsVirtualKeyCode:27});
      await send('Input.dispatchKeyEvent',{type:'keyUp',key:'Escape',code:'Escape',windowsVirtualKeyCode:27});
      await evaluate(`new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve(true))))`);
      expect(await evaluate(`!document.querySelector('dialog').open && document.activeElement.contains(document.getElementById('new-figure'))`)).toBe(true);
    }
    await evaluate(`document.getElementById('new-figure').click();document.querySelector('dialog').click()`);
    expect(await evaluate(`!document.querySelector('dialog').open`)).toBe(true);
    expect(await evaluate(`document.getElementById('linked-figure').closest('button')===null`)).toBe(true);
    await evaluate(`document.querySelector('.type-disclosure').open=true; new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)))`);
    await evaluate(`document.querySelector('.image-open').focus();document.querySelector('.image-open').click()`);
    expect(await evaluate(`document.querySelectorAll('dialog').length===1 && document.querySelector('dialog').open && document.querySelectorAll('.image-open button').length===0`)).toBe(true);
    expect(await evaluate(`document.querySelector('dialog h2').textContent`)).toBe('Catalogue figure');
    await evaluate(`new Promise(resolve=>{const dialog=document.querySelector('dialog');dialog.addEventListener('close',()=>resolve(true),{once:true});document.querySelector('.dialog-close').click();})`);
    expect(await evaluate(`!document.querySelector('dialog').open && document.activeElement.matches('.image-open')`)).toBe(true);
  } finally {
    socket?.close();
    // A failed spawn emits error/close without an exit event; preserve that error.
    if(chrome.pid!==undefined&&chrome.exitCode===null&&chrome.signalCode===null){
      const stopped=new Promise(resolve=>chrome.once('exit',resolve));
      // Only the disposable process group created above belongs to this test.
      // Browser shutdown must not consume the assertion timeout after all checks pass.
      try{process.kill(-chrome.pid,'SIGKILL');}catch(error){if(error.code!=='ESRCH')throw error;}
      await stopped;
    }
    await rm(profile,{recursive:true,force:true});
  }
},30000);
