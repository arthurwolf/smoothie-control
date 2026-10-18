import { chromium } from 'playwright-core';
import { resolve, sep } from 'node:path';
// Walks the Printer demo on a round display, screenshots each screen, reports engine key hints and
// scroll-more indicators (decoration nodes) and samples one indicator's vertical position to show the blip.
// Remote-only, like the other qualification scripts.
if (!process.env.NI_BUILD_REMOTE_JOB) throw new Error('Use the remote whole-job runner.');
const root = resolve('web/dist');
const server = Bun.serve({ hostname: '127.0.0.1', port: 18478, async fetch(request) { const pathname = decodeURIComponent(new URL(request.url).pathname); const path = resolve(root, '.' + (pathname === '/' ? '/index.html' : pathname)); if (path !== root && !path.startsWith(root + sep)) return new Response('Forbidden', { status: 403 }); const file = Bun.file(path); return (await file.exists()) ? new Response(file) : new Response('Not found', { status: 404 }); } });
const browser = await chromium.launch({ executablePath: '/snap/bin/chromium', headless: true, env: { ...process.env, HOME: '/home/arthur' }, args: ['--disable-dev-shm-usage'] });
const report: unknown[] = [];
try {
 for (const scheme of ['cross', 'encoder', 'two_button']) {
  const page = await (await browser.newContext({ viewport: { width: 1280, height: 800 } })).newPage();
  await page.addInitScript(s => localStorage.setItem('smoothie-control.controls.scheme', s), scheme);
  await page.goto('http://127.0.0.1:18478/?display=esp-round&zoom=actual');
  await page.getByRole('button', { name: 'Printer demo', exact: true }).click();
  await page.waitForSelector('.runtime-surface [data-node-id]');
  const labels = ['Print', 'Prepare', 'Tune', 'Settings'];
  for (let step = 0; step < labels.length; step++) {
   const label = labels[step]!;
   await page.goto('http://127.0.0.1:18478/?display=esp-round&zoom=actual');
   await page.getByRole('button', { name: 'Printer demo', exact: true }).click();
   await page.waitForSelector('.runtime-surface [data-node-id]');
   await page.locator('.runtime-surface').getByText(label, { exact: true }).first().click({ force: true });
   await page.waitForTimeout(600);
   const info = await page.evaluate(() => ({ title: document.querySelector('.runtime-surface')?.textContent?.slice(0, 40), hints: [...document.querySelectorAll('[data-node-id^="~hint."]')].map(e => e.getAttribute('data-node-id')), more: [...document.querySelectorAll('[data-node-id^="~more."]')].map(e => e.getAttribute('data-node-id')) }));
   let blip: unknown[] = [];
   if (info.more.length) { const handle = page.locator(`[data-node-id="${info.more[0]}"]`); for (let i = 0; i < 16; i++) { blip.push(new Bun.CryptoHasher('md5').update(await handle.screenshot()).digest('hex').slice(0, 6) as never); await page.waitForTimeout(60); } }
   await page.locator('.runtime-surface').first().screenshot({ path: `indicators-${scheme}-${step}-${label}.png` });
   report.push({ scheme, step, label, ...info, blip });
  }
 await page.context().close();
 }
} finally { await browser.close(); server.stop(); }
await Bun.write('indicators-report.json', JSON.stringify(report, null, 1));
console.log(JSON.stringify(report));
