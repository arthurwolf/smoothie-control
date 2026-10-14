// Drives headless Chromium over the DevTools protocol to verify the explorer. Usage: bun tools/verify-viewer.ts
// Writes verification/viewer-check.json plus screenshots. Uses an isolated temp profile and a random debug port.
import { spawn } from "node:child_process";
import { mkdtempSync, writeFileSync, mkdirSync } from "node:fs";
import { join } from "node:path";
import { tmpdir } from "node:os";

const root = new URL("..", import.meta.url).pathname;
const port = 9300 + Math.floor(Math.random() * 500);
const profile = mkdtempSync(join("/media/arthur/tmp", "viewer-verify-"));
const chrome = spawn("nice", ["-n", "19", "chromium", "--headless=new", "--no-sandbox", "--disable-gpu", "--allow-file-access-from-files",
  `--remote-debugging-port=${port}`, `--user-data-dir=${profile}`, "about:blank"], { stdio: "ignore" });

const sleep = (ms: number) => new Promise((r) => setTimeout(r, ms));
async function ws_url(): Promise<string> {
  for (let i = 0; i < 60; i++) {
    try { const l = await (await fetch(`http://127.0.0.1:${port}/json`)).json(); const p = l.find((x: any) => x.type === "page"); if (p) return p.webSocketDebuggerUrl; } catch {}
    await sleep(250);
  }
  throw new Error("chromium did not start");
}

type Result = { name: string; ok: boolean; detail?: string };
const results: Result[] = [];
const check = (name: string, ok: boolean, detail?: string) => { results.push({ name, ok, detail }); };

async function run() {
  const sock = new WebSocket(await ws_url());
  await new Promise((r) => (sock.onopen = r as any));
  let seq = 0; const pending = new Map<number, (v: any) => void>(); const failed: string[] = []; const console_errors: string[] = [];
  sock.onmessage = (m) => {
    const d = JSON.parse(String(m.data));
    if (d.id && pending.has(d.id)) { pending.get(d.id)!(d); pending.delete(d.id); }
    else if (d.method === "Network.loadingFailed") failed.push(`${d.params.errorText} ${d.params.requestId}`);
    else if (d.method === "Network.responseReceived" && d.params.response.status >= 400) failed.push(`${d.params.response.status} ${d.params.response.url}`);
    else if (d.method === "Runtime.exceptionThrown") console_errors.push(d.params.exceptionDetails.text + " " + (d.params.exceptionDetails.exception?.description ?? ""));
    else if (d.method === "Runtime.consoleAPICalled" && d.params.type === "error") console_errors.push(d.params.args.map((a: any) => a.value ?? a.description).join(" "));
  };
  const send = (method: string, params: any = {}) => new Promise<any>((res) => { const id = ++seq; pending.set(id, res); sock.send(JSON.stringify({ id, method, params })); });
  const evaluate = async (expr: string) => (await send("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true })).result?.result?.value;
  await send("Page.enable"); await send("Network.enable"); await send("Runtime.enable");
  mkdirSync(join(root, "verification"), { recursive: true });

  for (const vp of [{ name: "desktop", w: 1440, h: 900, mobile: false }, { name: "mobile-390", w: 390, h: 844, mobile: true }]) {
    await send("Emulation.setDeviceMetricsOverride", { width: vp.w, height: vp.h, deviceScaleFactor: 1, mobile: vp.mobile });
    await send("Page.navigate", { url: `file://${root}index.html` });
    await sleep(1800);
    const n_machines = await evaluate(`document.querySelectorAll('#machines li').length`);
    check(`${vp.name}: machine list rendered`, n_machines > 0, `${n_machines} machines`);
    const no_hscroll = await evaluate(`document.documentElement.scrollWidth <= window.innerWidth + 1`);
    check(`${vp.name}: no horizontal page scroll`, !!no_hscroll);
    // every machine: select and verify graph renders cards matching screens count and edges matching transitions
    const per_machine = await evaluate(`(async()=>{const out=[];const data=window.PANEL_DATA;for(const m of data.index){const g=data.graphs.find(x=>x.id===m.id);
      document.querySelector('#machines li[data-id="'+m.id+'"]').click();await new Promise(r=>setTimeout(r,60));
      const cards=document.querySelectorAll('.card').length;const acts=document.querySelectorAll('.act').length;
      const imgs=[...document.querySelectorAll('.card img')];const broken=imgs.filter(i=>i.getAttribute('src')&&i.complete&&i.naturalWidth===0).length;
      out.push({id:m.id,cards,screens:g.screens.length,acts,transitions:g.transitions.length,broken});}return out;})()`);
    const bad = per_machine.filter((x: any) => x.cards !== x.screens || x.acts !== x.transitions);
    check(`${vp.name}: card/edge counts match data for every machine`, bad.length === 0, bad.slice(0, 5).map((b: any) => b.id).join(", "));
    await sleep(800);
    const broken_list = await evaluate(`[...document.querySelectorAll('img')].filter(i=>i.getAttribute('src')&&i.complete&&i.naturalWidth===0).map(i=>i.getAttribute('src'))`);
    check(`${vp.name}: no broken images in last graph`, broken_list.length === 0, broken_list.slice(0, 5).join(", "));
    // select first machine, test fit / zoom / pan
    await evaluate(`document.querySelector('#machines li').click()`);
    await sleep(300);
    const t0 = await evaluate(`document.getElementById('world').style.transform`);
    await evaluate(`document.getElementById('zoom-in').click()`); await sleep(100);
    const t1 = await evaluate(`document.getElementById('world').style.transform`);
    check(`${vp.name}: zoom-in changes transform`, t0 !== t1);
    await send("Input.dispatchMouseEvent", { type: "mouseWheel", x: vp.w / 2, y: 300, deltaX: 0, deltaY: -240 }); await sleep(100);
    const t2 = await evaluate(`document.getElementById('world').style.transform`);
    check(`${vp.name}: wheel zoom changes transform`, t1 !== t2);
    await send("Input.dispatchMouseEvent", { type: "mousePressed", x: vp.w / 2, y: 200, button: "left", clickCount: 1 });
    await send("Input.dispatchMouseEvent", { type: "mouseMoved", x: vp.w / 2 + 80, y: 230, button: "left" });
    await send("Input.dispatchMouseEvent", { type: "mouseReleased", x: vp.w / 2 + 80, y: 230, button: "left", clickCount: 1 });
    await sleep(100);
    const t3 = await evaluate(`document.getElementById('world').style.transform`);
    check(`${vp.name}: drag pans`, t2 !== t3);
    await evaluate(`document.getElementById('fit').click()`); await sleep(100);
    const t4 = await evaluate(`document.getElementById('world').style.transform`);
    check(`${vp.name}: Fit restores a different view`, t4 !== t3);
    // select a node and an action, details show evidence links
    await evaluate(`document.querySelector('.card').click()`); await sleep(100);
    const det_s = await evaluate(`document.getElementById('details').innerText.length`);
    const links = await evaluate(`document.querySelectorAll('#details a').length`);
    check(`${vp.name}: screen details with evidence links`, det_s > 40 && links > 0, `${links} links`);
    await evaluate(`document.querySelector('.act').dispatchEvent(new MouseEvent('click',{bubbles:true}))`); await sleep(100);
    check(`${vp.name}: action details show`, !!(await evaluate(`document.getElementById('details').innerText.startsWith('Action:')`)));
    // image dialog: open via details image, close via Escape, via backdrop, via image click
    const opened = await evaluate(`(()=>{const c=[...document.querySelectorAll('.card')].find(c=>c.querySelector('img'));if(!c)return false;c.click();const t=document.querySelector('#details img.thumbimg');if(!t)return false;t.click();return document.getElementById('image-dialog').open})()`);
    check(`${vp.name}: image opens in native dialog`, !!opened);
    await send("Input.dispatchKeyEvent", { type: "keyDown", key: "Escape", code: "Escape", windowsVirtualKeyCode: 27 }); await send("Input.dispatchKeyEvent", { type: "keyUp", key: "Escape", code: "Escape", windowsVirtualKeyCode: 27 });
    await sleep(150);
    check(`${vp.name}: Escape closes dialog`, !(await evaluate(`document.getElementById('image-dialog').open`)));
    await evaluate(`document.querySelector('#details img.thumbimg').click()`);
    await evaluate(`document.getElementById('dialog-img').click()`); await sleep(100);
    check(`${vp.name}: image click closes dialog`, !(await evaluate(`document.getElementById('image-dialog').open`)));
    await evaluate(`document.querySelector('#details img.thumbimg').click()`);
    await evaluate(`document.getElementById('image-dialog').dispatchEvent(new MouseEvent('click',{bubbles:true}))`); await sleep(100);
    check(`${vp.name}: backdrop click closes dialog`, !(await evaluate(`document.getElementById('image-dialog').open`)));
    if (vp.mobile) {
      await evaluate(`document.getElementById('toggle-list').click()`); await sleep(300);
      check(`mobile-390: machine list drawer opens`, !!(await evaluate(`document.getElementById('app').classList.contains('list-open')`)));
    }
    const shot = await send("Page.captureScreenshot", { format: "png" });
    writeFileSync(join(root, `verification/viewer-${vp.name}.png`), Buffer.from(shot.result.data, "base64"));
  }
  check("no failed/404 resource loads", failed.length === 0, failed.slice(0, 5).join(" | "));
  check("no console errors/exceptions", console_errors.length === 0, console_errors.slice(0, 3).join(" | "));
  const fails = results.filter((r) => !r.ok);
  writeFileSync(join(root, "verification/viewer-check.json"), JSON.stringify({ generated: new Date().toISOString(), passed: results.length - fails.length, failed: fails.length, results }, null, 1));
  console.log(JSON.stringify({ type: "summary", passed: results.length - fails.length, failed: fails.length, failures: fails }));
  sock.close();
}
try { await run(); } finally { chrome.kill(); }
