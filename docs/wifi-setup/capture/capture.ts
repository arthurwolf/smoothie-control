// Captures the browser-preview screenshots for docs/wifi-setup/index.html.
//
//   bun docs/wifi-setup/capture/capture.ts <dist-dir> [out-dir]
//
// <dist-dir> is a production build of web/ (serve a COPY from scratch; this script serves it on its own random
// 127.0.0.1 port, never the user's preview on 18474). Everything captured here is BROWSER PREVIEW with a SIMULATED
// network (packages/browser-platform/src/composition/host_preview.ts). Nothing here is hardware evidence.
// Compilation is not done here: the dist comes from the remote ni-build route (web/scripts/build-remote.sh).
import { chromium, type Page, type Browser } from 'playwright-core';
import { resolve, sep, join } from 'node:path';
import { mkdirSync, writeFileSync } from 'node:fs';

const dist = resolve(process.argv[2] ?? '');
const out = resolve(process.argv[3] ?? join(import.meta.dir, '..', 'shots'));
if (!process.argv[2]) throw new Error('usage: bun capture.ts <dist-dir> [out-dir]');
mkdirSync(out, { recursive: true });

const server = Bun.serve({ hostname: '127.0.0.1', port: 0, async fetch(request) {
 const pathname = decodeURIComponent(new URL(request.url).pathname);
 const path = resolve(dist, '.' + (pathname === '/' ? '/index.html' : pathname));
 if (!path.startsWith(dist + sep)) return new Response('Forbidden', { status: 403 });
 const file = Bun.file(path);
 return await file.exists() ? new Response(file) : new Response('Not found', { status: 404 });
} });
const base = `http://127.0.0.1:${server.port}/`;
const browser: Browser = await chromium.launch({ executablePath: '/snap/bin/chromium', headless: true, env: { ...process.env, HOME: '/home/arthur' }, args: ['--disable-dev-shm-usage'] });

interface Shot { file: string; title: string; viewport: string; note: string }
const shots: Shot[] = [];
const checks: { name: string; ok: boolean; detail?: string }[] = [];
const evidence: Record<string, unknown> = {};
const check = (name: string, ok: boolean, detail?: string): void => { checks.push({ name, ok, ...(detail === undefined ? {} : { detail }) }); console.log(ok ? 'ok  ' : 'FAIL', name, detail ?? ''); };
const sleep = (ms: number): Promise<void> => new Promise(done => setTimeout(done, ms));

async function open_page(display: string, viewport = { width: 1280, height: 1400 }): Promise<Page> {
 const context = await browser.newContext({ viewport, deviceScaleFactor: 2 });
 const page = await context.newPage();
 page.on('pageerror', error => check('no page error', false, error.message));
 await page.goto(`${base}?display=${display}&zoom=actual`);
 await page.getByRole('button', { name: 'Printer demo', exact: true }).click();
 await page.waitForFunction(() => document.querySelector('.runtime-surface [data-node-id=n2]')?.textContent === 'Printer status', null, { timeout: 30000 });
 // The demo-ready toast overlaps the panel's bottom edge until it times out; wait it out so the crops stay clean.
 await page.waitForFunction(() => !document.body.innerText.includes('Printer demo ready'), null, { timeout: 12000 }).catch(() => undefined);
 return page;
}
const focused = (page: Page): Promise<string> => page.evaluate(() => {
 const element = document.querySelector('.runtime-surface [data-focused="true"]') as HTMLElement | null;
 return element ? `${element.dataset['nodeId']}:${(element.getAttribute('aria-label') || element.textContent || '').trim()}` : '';
});
/** Encoder or two-button keyboard navigation: turn right until the focus matches, then press Click. Visible items only. */
async function nav(page: Page, name: string, press = true): Promise<void> {
 for (let i = 0; i < 40; i++) {
  if ((await focused(page)).includes(name)) { if (press) { await page.keyboard.press('Space'); await sleep(450); } return; }
  await page.keyboard.press('ArrowDown'); await sleep(60);
 }
 throw new Error(`no focus on ${name}, last ${await focused(page)}`);
}
/** Pointer tap on a button, scrolling the panel first when it sits below the fold (the more-indicator canvas covers it). */
async function tap(page: Page, name: string): Promise<void> {
 for (let i = 0; i < 14; i++) {
  await page.locator('.runtime-surface').scrollIntoViewIfNeeded();
  const box = (await page.locator('.runtime-surface').boundingBox())!;
  const point = await page.evaluate(label => {
   const target = Array.from(document.querySelectorAll('.runtime-surface button')).find(e => [e.getAttribute('aria-label'), e.textContent].some(t => (t || '').trim().startsWith(label))) as HTMLElement | undefined;
   if (!target) return null;
   const r = target.getBoundingClientRect(); const x = r.x + r.width / 2, y = r.y + r.height / 2; const top = document.elementFromPoint(x, y);
   return { x, y, ok: !!top && (target === top || target.contains(top)) };
  }, name);
  if (point?.ok) { await page.mouse.click(point.x, point.y); await sleep(450); return; }
  await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2); await page.mouse.wheel(0, 120); await sleep(250);
 }
 throw new Error(`cannot tap ${name}`);
}
const panel_text = (page: Page): Promise<string> => page.locator('.runtime-surface').innerText();
async function wait_panel(page: Page, needle: string, timeout = 15000): Promise<boolean> {
 try { await page.waitForFunction(text => (document.querySelector('.runtime-surface') as HTMLElement).innerText.includes(text), needle, { timeout, polling: 50 }); return true; } catch { return false; }
}
async function shot(page: Page, file: string, title: string, viewport: string, note: string): Promise<void> {
 // The floating Controls card can overlap large panels; hide it (layout kept) for the panel crop only.
 await page.evaluate(() => { (document.querySelector('.controls-card') as HTMLElement | null)?.style.setProperty('visibility', 'hidden'); });
 await page.locator('.runtime-surface').screenshot({ path: join(out, file) });
 await page.evaluate(() => { (document.querySelector('.controls-card') as HTMLElement | null)?.style.removeProperty('visibility'); });
 shots.push({ file, title, viewport, note });
}
async function full(page: Page, file: string, title: string, viewport: string, note: string): Promise<void> {
 await page.screenshot({ path: join(out, file), fullPage: true });
 shots.push({ file, title, viewport, note });
}
const open_simulation_panel = async (page: Page): Promise<void> => { await page.locator('.host-preview-toggle').click(); await sleep(150); };
async function set_scheme(page: Page, label: string): Promise<void> { await page.locator('.scheme-switch button', { hasText: label }).click(); await sleep(200); }
async function entry(page: Page): Promise<{ mode: string; title: string; draft: string; hint: string; keys: string[] } | null> {
 return page.evaluate(() => {
  const root = document.querySelector('.entry-screen') as HTMLElement | null;
  if (!root || root.hidden) return null;
  return { mode: root.dataset['mode'] ?? '', title: root.querySelector('.entry-title')?.textContent ?? '', draft: root.querySelector('.entry-draft')?.textContent ?? '', hint: root.querySelector('.entry-hint')?.textContent ?? '', keys: Array.from(root.querySelectorAll('.entry-key')).map(k => `${k.textContent}${k.getAttribute('data-selected') === 'true' ? '*' : ''}`) };
 });
}
const field_point = (page: Page, id: string): Promise<{ x: number; y: number }> => page.evaluate(node => { const r = document.querySelector(`.runtime-surface [data-node-id="${node}"]`)!.getBoundingClientRect(); return { x: r.x + r.width / 2, y: r.y + r.height / 2 }; }, id);

try {
 // ---- 1. Wi-Fi states, 360 x 360 square (rectangular ESP32 panel preset) -----------------------------------------
 {
  const vp = 'ESP32 square 360x360';
  const page = await open_page('esp-square');
  await open_simulation_panel(page);
  await nav(page, 'Settings'); await shot(page, 'settings-menu.png', 'Settings menu with the new Wi-Fi, Display and Live data entries', vp, 'Settings screen of the printer demo; the first three entries are new.');
  await nav(page, 'Wi-Fi');
  check('wifi screen open', await wait_panel(page, 'No network chosen'));
  await shot(page, 'wifi-state-1-no-credentials.png', 'Wi-Fi: no credentials', vp, 'Simulated state no_credentials: nothing chosen yet.');
  // Scan list and pick a network.
  await tap(page, 'Scan'); check('scan list shown', await wait_panel(page, 'Workshop WiFi'));
  await sleep(300);
  await shot(page, 'wifi-networks-list.png', 'Wi-Fi networks list after a scan', vp, 'Simulated scan result (invented network names, strongest first, * = password needed).');
  // A secured network without a saved password: the simulation rejects it (it needs 8 or more password characters).
  await tap(page, 'Workshop WiFi');
  const connecting = await wait_panel(page, 'Connecting', 8000);
  check('connecting state observed', connecting);
  if (connecting) await shot(page, 'wifi-state-2-connecting.png', 'Wi-Fi: connecting', vp, 'Simulated state connecting (the simulation holds it for 1.5 s).');
  check('secured network without password fails', await wait_panel(page, 'Wrong password', 8000));
  await shot(page, 'wifi-state-5a-failed-wrong-password.png', 'Wi-Fi: failed, secured network without a password', vp, 'Simulated: a secured network needs a password of 8 or more characters; the reason is shown under the status.');
  // An open network connects.
  await tap(page, 'Scan'); await wait_panel(page, 'Guest'); await tap(page, 'Guest');
  check('connected + internet online', await wait_panel(page, 'Internet · online', 15000));
  await shot(page, 'wifi-state-3-connected-online.png', 'Wi-Fi: connected, internet online', vp, 'Simulated state connected with internet online (invented SSID, IP and signal). Network "Guest" is an open simulated network.');
  await full(page, 'preview-overview-connected.png', 'Browser preview overview: panel plus the PREVIEW-ONLY simulation controls', 'desktop 1280x1400', 'Whole page: the simulation panel states what is simulated.');
  // Internet offline.
  await page.locator('.host-preview-override label', { hasText: 'Internet offline' }).click();
  check('internet offline state', await wait_panel(page, 'Internet: offline', 15000));
  await shot(page, 'wifi-state-4-internet-offline.png', 'Wi-Fi: connected, internet offline', vp, 'Forced with the simulation control "Internet offline".');
  // Failed.
  await page.locator('.host-preview-override label', { hasText: 'Connection fails' }).click();
  check('failed state', await wait_panel(page, 'Failed', 15000) || (await panel_text(page)).toLowerCase().includes('fail'));
  await shot(page, 'wifi-state-5-failed.png', 'Wi-Fi: connection failed', vp, 'Forced with the simulation control "Connection fails".');
  await page.locator('.host-preview-override label', { hasText: 'Normal' }).click();
  await wait_panel(page, 'Internet · online', 15000);
  // Off.
  await tap(page, 'Wi-Fi: on'); check('wifi off state', await wait_panel(page, 'Wi-Fi: off', 5000));
  await sleep(300);
  await shot(page, 'wifi-state-6-off.png', 'Wi-Fi: switched off', vp, 'Wi-Fi toggle off (wifi.enabled = false).');
  await page.context().close();
 }

 // ---- 2. Display settings, persistence, live ISS ----------------------------------------------------------------
 {
  const vp = 'ESP32 square 360x360';
  const page = await open_page('esp-square');
  await open_simulation_panel(page);
  await nav(page, 'Settings'); await nav(page, 'Display');
  check('display screen open', await wait_panel(page, 'Brightness'));
  await shot(page, 'display-settings-brightness-80.png', 'Display settings, brightness 80 (default)', vp, 'Brightness and timeout number fields plus the sound toggle.');
  await set_scheme(page, 'Off'); // native inputs for a typed value; the entry screen is covered in section 3
  const field = page.locator('.runtime-surface input').first();
  await field.fill('40'); await page.keyboard.press('Enter'); await sleep(500);
  const stored = await page.evaluate(() => localStorage.getItem('smoothie-control.preview.settings.v1'));
  evidence['localStorage_after_brightness_40'] = stored ? JSON.parse(stored) : null;
  check('brightness 40 saved immediately (preview storage)', !!stored && JSON.parse(stored)['display.brightness'] === 40, stored ?? 'none');
  await shot(page, 'display-settings-brightness-40.png', 'Display settings after committing brightness 40', vp, 'Committed with the field change event; no Save button. Preview storage received the value at once (see capture-report.json).');
  await full(page, 'display-settings-saved-overview.png', 'Display settings with the simulation panel (saved settings line)', 'desktop 1280x1400', 'The simulation panel reports saved settings as persisted in this browser.');
  // Reload: the value must survive.
  await page.reload();
  await page.getByRole('button', { name: 'Printer demo', exact: true }).click();
  await page.waitForFunction(() => document.querySelector('.runtime-surface [data-node-id=n2]')?.textContent === 'Printer status', null, { timeout: 30000 });
  await set_scheme(page, 'Encoder');
  await nav(page, 'Settings'); await nav(page, 'Display');
  const after_reload = await page.locator('.runtime-surface input').first().inputValue();
  check('brightness 40 survives a page reload', after_reload === '40', after_reload);
  evidence['brightness_after_reload'] = after_reload;
  await page.context().close();
 }
 {
  const vp = 'ESP32 square 360x360';
  const page = await open_page('esp-square');
  await open_simulation_panel(page);
  await nav(page, 'Settings'); await tap(page, 'Live data');
  check('live screen needs internet when Wi-Fi has nothing chosen', await wait_panel(page, 'Needs internet'));
  await shot(page, 'live-iss-needs-internet.png', 'Live: ISS without internet', vp, 'No network chosen, so the screen shows its needs-internet state.');
  await tap(page, 'Back'); await tap(page, 'Wi-Fi'); await tap(page, 'Scan'); await wait_panel(page, 'Guest'); await tap(page, 'Guest');
  await wait_panel(page, 'Internet · online', 15000);
  await tap(page, 'Back'); await tap(page, 'Live data');
  const has_data = await wait_panel(page, 'Latitude: ', 20000) && !(await panel_text(page)).includes('Latitude: -');
  const live_dd = await page.locator('.host-preview-state div', { hasText: 'Live data' }).locator('dd').innerText();
  evidence['live_source_text'] = live_dd;
  check('live ISS data shown after connecting', has_data, live_dd);
  await sleep(500);
  await shot(page, 'live-iss-data.png', 'Live: ISS with data', vp, `Data source in this capture run: ${live_dd}`);
  await full(page, 'live-iss-overview.png', 'Live: ISS with the simulation panel naming the data source', 'desktop 1280x1400', `Simulation panel says: ${live_dd}`);
  await page.context().close();
 }

 // ---- 3. Text entry: grid and scan, round 360 and rectangular 800 x 480 ---------------------------------------
 for (const [display, vp, slug] of [['esp-round', 'ESP32 round 360x360', 'round'], ['panel-landscape', 'Landscape panel 800x480', 'landscape']] as const) {
  // Scan mode: encoder scheme, keyboard activate. SSID field, then secret password field.
  {
   const page = await open_page(display);
   await nav(page, 'Settings'); await nav(page, 'Wi-Fi');
   await wait_panel(page, 'Network');
   await nav(page, 'Network name');
   let view = await entry(page);
   check(`scan mode opens (${slug})`, view?.mode === 'scan', JSON.stringify(view));
   await shot(page, `entry-scan-level1-${slug}.png`, `Entry screen, scan mode, level 1 (groups), ${slug}`, vp, 'Encoder scheme, activated with the keyboard: choose a group.');
   await page.keyboard.press('ArrowDown'); await page.keyboard.press('ArrowDown'); await page.keyboard.press('Space'); await sleep(150);
   view = await entry(page);
   check(`scan level 2 (${slug})`, view?.hint === 'Choose a character', JSON.stringify(view));
   await shot(page, `entry-scan-level2-${slug}.png`, `Entry screen, scan mode, level 2 (characters of one group), ${slug}`, vp, 'Inside a group: cycle its characters; "< back" returns to the groups.');
   await page.keyboard.press('Space'); await sleep(150); // pick the first character of the group
   await page.keyboard.press('Escape'); await sleep(200); // Back discards
   check(`scan Back discards (${slug})`, (await entry(page)) === null);
   // Secret field in scan mode.
   await nav(page, 'Password');
   await page.keyboard.press('ArrowDown'); await page.keyboard.press('Space'); await sleep(100); // group 2 ("def" region)
   await page.keyboard.press('Space'); await sleep(80); // first char of that group
   view = await entry(page);
   await shot(page, `entry-scan-password-reveal-${slug}.png`, `Entry screen, scan mode, secret field, last character briefly shown, ${slug}`, vp, 'Right after a character is added the last one is visible for 1 s.');
   await sleep(1400);
   view = await entry(page);
   check(`secret masked after reveal (${slug})`, !!view && /^[•|]+$/.test(view.draft.replace(/\s/g, '')), JSON.stringify(view));
   await shot(page, `entry-scan-password-masked-${slug}.png`, `Entry screen, scan mode, secret field masked, ${slug}`, vp, 'After the reveal time the draft shows only bullets.');
   await page.context().close();
  }
  // Grid mode: cross scheme (direction keys), pointer click on the field also yields grid.
  {
   const page = await open_page(display);
   await nav(page, 'Settings'); await nav(page, 'Wi-Fi');
   await wait_panel(page, 'Network');
   await set_scheme(page, 'Cross'); // direction keys now move the highlight spatially, so navigate first
   const point = await field_point(page, 'wifi_ssid');
   await page.mouse.click(point.x, point.y); await sleep(350);
   let view = await entry(page);
   check(`grid mode opens (${slug})`, view?.mode === 'grid', JSON.stringify(view));
   await shot(page, `entry-grid-empty-${slug}.png`, `Entry screen, grid mode, empty SSID field, ${slug}`, vp, 'Cross scheme / pointer: keyboard grid, arrow keys move the highlight.');
   // Physical keyboard probe: recorded as evidence, NOT as a pass/fail check (see the finding in the report).
   await page.keyboard.type('abc'); await sleep(150);
   evidence[`physical_keyboard_typed_abc_draft_${slug}`] = (await entry(page))?.draft ?? null;
   await page.keyboard.press('Control+a'); for (let i = 0; i < 6; i++) await page.keyboard.press('Backspace');
   await sleep(100);
   // On-screen keys (pointer / touch) and direction keys, the intended grid-mode input.
   const press_key = async (label: string): Promise<void> => { await page.locator('.entry-key', { hasText: new RegExp(`^${label}$`) }).click(); await sleep(60); };
   const before = await entry(page);
   if ((before?.draft ?? '|') !== '|') { for (let i = 0; i < 24; i++) await press_key('Del'); }
   for (const ch of ['G', 'a', 'r', 'a', 'g', 'e']) {
    if (ch === 'G') { await press_key('aA'); await press_key('G'); } else await press_key(ch); // shift is one-shot
   }
   for (let i = 0; i < 3; i++) { await page.keyboard.press('ArrowRight'); await sleep(40); }
   await page.keyboard.press('ArrowDown'); await sleep(150);
   view = await entry(page);
   check(`grid on-screen keys typed Garage (${slug})`, view?.draft === 'Garage|', JSON.stringify(view));
   await shot(page, `entry-grid-typed-${slug}.png`, `Entry screen, grid mode, SSID typed with the on-screen keys, ${slug}`, vp, 'Typed by clicking the on-screen keys (touch/pointer); direction keys moved the highlight afterwards.');
   await page.locator('.entry-key', { hasText: /^Done$/ }).click(); await sleep(700);
   check(`grid Done commits ssid (${slug})`, await wait_panel(page, 'Garage', 6000));
   await shot(page, `entry-grid-committed-${slug}.png`, `Wi-Fi screen after Done, ${slug}`, vp, 'The committed draft went through set_setting wifi.ssid; the screen now shows the new network name.');
   // Password in grid mode.
   const pw = await field_point(page, 'wifi_password');
   await page.mouse.click(pw.x, pw.y); await sleep(350);
   for (const ch of 'hunter22') { await page.locator('.entry-key', { hasText: new RegExp(`^${ch}$`) }).click(); await sleep(40); }
   await shot(page, `entry-grid-password-reveal-${slug}.png`, `Entry screen, grid mode, secret field, last character visible, ${slug}`, vp, 'Secret field: only the newest character is shown for 1 s.');
   await sleep(1400);
   view = await entry(page);
   check(`grid secret masked (${slug})`, !!view && !view.draft.includes('hunter') && view.draft.length >= 8, JSON.stringify(view));
   await shot(page, `entry-grid-password-masked-${slug}.png`, `Entry screen, grid mode, secret field masked, ${slug}`, vp, 'Masked draft.');
   await page.keyboard.press('Escape'); await sleep(200);
   check(`grid Back closes (${slug})`, (await entry(page)) === null);
   await page.context().close();
  }
 }
} finally {
 await browser.close(); server.stop();
 const failed = checks.filter(c => !c.ok);
 writeFileSync(join(out, 'capture-report.json'), JSON.stringify({ generated: new Date().toISOString().replace('T', ' ').slice(0, 19), build: 'production build of web/ made on ni-vm with web/scripts/build-remote.sh (ni-build job 721dee534e344a86bf12ad8f648f180e)', browser: 'chromium headless (Playwright), devicePixelRatio 2', shots, checks, evidence, failed: failed.length }, null, 1));
 console.log(`${shots.length} shots, ${checks.length} checks, ${failed.length} failed`);
 process.exitCode = failed.length ? 1 : 0;
}
