import { chromium } from 'playwright-core';
import { resolve, sep } from 'node:path';
import { fixture_module } from '../../packages/plugins/src/test/fixture-module';

/** Run against a compiled tree inside the remote qualification job only. */
if (!process.env.NI_BUILD_REMOTE_JOB) throw new Error('Run browser qualification through ni-build.');
const root = resolve('web/dist');
const server = Bun.serve({ hostname: '127.0.0.1', port: 0, async fetch(request) {
 const pathname = decodeURIComponent(new URL(request.url).pathname); const path = resolve(root, `.${pathname === '/' ? '/index.html' : pathname}`);
 if (!path.startsWith(root + sep)) return new Response('Forbidden', { status: 403 });
 const file = Bun.file(path); return await file.exists() ? new Response(file) : new Response('Not found', { status: 404 });
} });
let browser: Awaited<ReturnType<typeof chromium.launch>> | undefined;
let active_page: import('playwright-core').Page | undefined;
const launch = async () => await chromium.launch({ executablePath: '/snap/bin/chromium', headless: true, env: { ...process.env, HOME: '/home/arthur' }, args: ['--disable-dev-shm-usage','--use-gl=angle','--use-angle=vulkan','--enable-features=Vulkan','--ozone-platform=headless'] });
const failures: string[] = []; let checks = 0;
function check(condition: boolean, message: string): void { checks++; if (!condition) throw new Error(message); }
try {
 browser = await launch();
 const context = await browser.newContext({ viewport: { width: 1440, height: 1000 } });
 const page = await context.newPage(); active_page = page; page.on('pageerror', error => failures.push(error.message)); page.on('console', message => { if (message.type() === 'error') failures.push(`console: ${message.text()} ${message.location().url}`); });
 const requests: string[] = []; page.on('request', request => requests.push(request.url()));
 await page.goto(`http://127.0.0.1:${server.port}/`);
 const connection=page.locator('.connection-status');
 for(const width of [390,1440]){
  await page.setViewportSize({width,height:width===390?844:1000});
  await connection.waitFor();
  check(await connection.isVisible() && (await connection.innerText()).startsWith('Connect ·'), 'Missing direct Connect action at '+width);
  const demo=page.locator('.header-actions .quiet-button span');
  check(await demo.isVisible() && await demo.evaluate(el=>parseFloat(getComputedStyle(el).fontSize)>=11),'Demo label missing at '+width);
  check(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),'First visit overflows at '+width);
  await connection.click();
  await page.locator('#platform-setup [data-field=transport]').waitFor();
  await page.waitForFunction(()=>document.querySelector('#platform-setup [data-field=saved_profile] option')?.textContent==='No saved profiles');
  check(await page.locator('#platform-setup [data-field=saved_profile]').isDisabled(),'Empty profile selector accepted input');
  check(await page.evaluate(()=>{
   const section=document.querySelector('#platform-setup [data-connection-setup]')?.getBoundingClientRect();
   return !!section && section.top>=0 && section.top<innerHeight;
  }),'Connection not visible on opening setup');
  check(await connection.getAttribute('aria-expanded')==='true','Connection did not open setup');
  check(await page.evaluate(()=>document.activeElement?.id==='platform-setup'),'Setup did not receive focus');
  if(width===390)await page.locator('.setup-toggle').click();
 }
 await page.getByRole('heading', { name: 'Package setup' }).waitFor();
 check(await page.getByText('Your panel, any display.', { exact: true }).isVisible(), 'Empty package state missing');
 check(await page.locator('.connection-status').innerText().then(text=>text.toLowerCase().includes('disconnected')), 'Browser connected without permission');
 check(!(await page.locator('body').innerText()).includes('Invalid PrimeUI License'), 'Selected UI dependency requires an unavailable license');
 // Use draft addresses only. No controller or serial picker is opened.
 const setup=page.locator('#platform-setup [data-connection-setup]');
 const transport=setup.locator('[data-field=transport]');
 const endpoint=setup.locator('[data-field=endpoint]');
 const control=setup.locator('[data-field=allow_control]');
 const console_access=setup.locator('[data-field=allow_console]');
 const serial_supported=await transport.locator('option[value=serial]').isEnabled();
 const submit=setup.locator('[data-action=connect]');
 const feedback=setup.locator('[role=status]');
 if(serial_supported){
  await transport.selectOption('serial');
  await submit.click();
  check((await feedback.innerText()).includes('baud rate'),'Missing baud validation');
 }else{
  check(await submit.isDisabled(),'Unavailable serial connection enabled');
 }
 await transport.selectOption('http');
 check(await feedback.count()===0,'Stale serial validation');
 await endpoint.fill('http://first.invalid/');
 await control.check();
 await console_access.check();
 await transport.selectOption('websocket');
 check(await endpoint.inputValue()==='', 'HTTP address carried over to WebSocket');
 check(!await control.isChecked()&&!await console_access.isChecked(), 'Transport change retained grants');
 await endpoint.fill('ws://second.invalid/');
 await submit.click();
 check((await feedback.innerText()).includes('/command'),'Missing WebSocket path validation');
 // A32/A33: re-open the exact connection form at phone width and provoke
 // only an invalid, non-routable draft. Keep controls in view after validation.
 await page.setViewportSize({width:390,height:844});
 await page.locator('.connection-status').click();
 await page.waitForFunction(()=>{
  const form=document.querySelector('#platform-setup [data-connection-setup]');
  const r=form?.getBoundingClientRect();
  return !!r&&r.top>=0&&r.top<innerHeight&&document.documentElement.scrollWidth<=innerWidth;
 });
 await endpoint.fill('ws://phone-layout.invalid/');
 await submit.click();
 check((await feedback.innerText()).includes('/command'),'Missing phone WebSocket draft validation');
 check(await page.evaluate(()=>{
  const panel=document.querySelector('#platform-setup')?.getBoundingClientRect();
  const feedback=document.querySelector('#platform-setup [role=status]')?.getBoundingClientRect();
  return !!panel&&!!feedback&&panel.top<innerHeight&&panel.bottom>0&&feedback.top>=0&&feedback.bottom<=innerHeight&&document.documentElement.scrollWidth<=innerWidth;
 }), 'Phone setup or validation feedback moved outside the viewport');
 await page.screenshot({path:'browser-phone-setup-validation.png'});
 await endpoint.fill('ws://second.invalid/');
 await page.setViewportSize({width:1440,height:1000});
 if(serial_supported){
  await transport.selectOption('serial');
  await setup.locator('[data-field=baud_rate]').fill('115200');
 }
 await transport.selectOption('http');
 check(await endpoint.inputValue()==='http://first.invalid/', 'Lost HTTP draft');
 await control.check();
 await endpoint.fill('http://third.invalid/');
 check(!await control.isChecked(), 'A different address inherited control');
 await transport.selectOption('websocket');
 check(await endpoint.inputValue()==='ws://second.invalid/', 'Lost WebSocket draft');
 check(await feedback.count()===0,'Stale WebSocket validation');
 if(serial_supported){
  await transport.selectOption('serial');
  check(await setup.locator('[data-field=baud_rate]').inputValue()==='115200', 'Lost serial draft');
 }
 const volume=page.locator('#platform-setup [data-field=volume-percent]');
 check(await volume.inputValue()==='30','Default volume should read 30 percent');
 await volume.fill('65');
 await page.locator('#appearance-theme').selectOption('blueprint-dark');
 await page.waitForFunction(() => document.documentElement.dataset.theme === 'blueprint-dark');
 await page.reload(); await page.waitForFunction(() => document.documentElement.dataset.theme === 'blueprint-dark'); checks++;
 check(await volume.inputValue()==='65','Volume did not survive a reload as 65 percent');
 const screen = 'schema_version: "0.1"\nid: synthetic-browser-test\nroot:\n  id: root\n  kind: container\n  layout: {direction: column, width: {percent: 100}, height: {percent: 100}}\n  children:\n    - id: test-label\n      kind: text\n      text: Synthetic browser qualification\n      layout: {height: 40}\n    - id: test-edit\n      kind: text_input\n      value: initial\n      a11y: {label: Synthetic text input}\n      max_length: 32\n      layout: {height: 40}\n    - id: test-plugin\n      kind: button\n      text: Synthetic plugin trap\n      a11y: {label: Synthetic plugin trap}\n      layout: {height: 40}\n      events:\n        activate:\n          - {kind: run_plugin, plugin_id: synthetic-trap, entry: main}\n';
 const bytes = new TextEncoder().encode(screen); const digest = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
 const sha = [...digest].map(value => value.toString(16).padStart(2, '0')).join('');
 const guest = fixture_module({ trap_init: true });
 const guest_digest = new Uint8Array(await crypto.subtle.digest('SHA-256', guest.slice().buffer));
 const guest_sha = [...guest_digest].map(value => value.toString(16).padStart(2, '0')).join('');
 const manifest = `schema_version: "0.1"\npackage_id: synthetic-browser-test\npackage_version: "1.0.0"\nentry_screen: test.yaml\nfiles:\n  - path: test.yaml\n    byte_length: ${bytes.length}\n    sha256: "${sha}"\n    media_type: application/yaml\n  - path: trap.wasm\n    byte_length: ${guest.length}\n    sha256: "${guest_sha}"\n    media_type: application/wasm\nplugins:\n  - id: synthetic-trap\n    wasm_path: trap.wasm\n    permissions: []\n    limits: {}\n`;
 await page.locator('.setup-toggle').click();
 await page.getByLabel('Individual package files').setInputFiles([
  { name: 'package.yaml', mimeType: 'application/yaml', buffer: Buffer.from(manifest) },
  { name: 'test.yaml', mimeType: 'application/yaml', buffer: Buffer.from(screen) },
  { name: 'trap.wasm', mimeType: 'application/wasm', buffer: Buffer.from(guest) },
 ]);
 await page.getByText('Synthetic browser qualification', { exact: true }).waitFor(); checks++;
 await page.getByRole('textbox', { name: 'Synthetic text input' }).fill('Edited Unicode 日本');
 check(await page.getByRole('textbox', { name: 'Synthetic text input' }).inputValue() === 'Edited Unicode 日本', 'Rendered input lost Unicode draft');
 const worker_ready = page.waitForEvent('worker');
 await page.getByRole('button', { name: 'Synthetic plugin trap', exact: true }).click();
 await worker_ready; checks++;
 await page.waitForFunction(() => document.querySelector('[data-node-id="test-plugin"]')?.getAttribute('aria-busy') === 'false');
 check(await page.getByRole('button', { name: 'Synthetic plugin trap', exact: true }).getAttribute('aria-busy') === 'false', 'Plugin trap left content action busy');
 await page.getByLabel('Individual package files').setInputFiles([{ name: 'package.yaml', mimeType: 'application/yaml', buffer: Buffer.from('invalid synthetic package') }]);
 await page.getByRole('alert').first().waitFor();
 check(await page.getByText('Synthetic browser qualification', { exact: true }).isVisible(), 'Rejected import replaced the visible valid package');
 await page.screenshot({ path: 'browser-desktop.png', fullPage: true });
 await page.setViewportSize({ width: 390, height: 844 });
 await page.waitForFunction(() => document.documentElement.scrollWidth <= 390);
 check(await page.getByText('Synthetic browser qualification', { exact: true }).isVisible(), 'Narrow viewport lost selected content');
 await page.screenshot({ path: 'browser-narrow.png', fullPage: true });
 await page.reload(); await page.locator('.setup-toggle').click(); await page.getByRole('button', { name: 'Select stored interface', exact: true }).waitFor();
 check(await page.getByText('Your panel, any display.', { exact: true }).isVisible(), 'Reload silently started stored content');
 await page.getByRole('button', { name: 'Select stored interface', exact: true }).click();
 await page.getByText('Synthetic browser qualification', { exact: true }).waitFor(); checks++;
 check(requests.every(url => url.startsWith(`http://127.0.0.1:${server.port}/`)), 'Application made an unsolicited external request');
 check(failures.length === 0, `Unhandled browser errors: ${failures.join('; ')}`);
 await context.close();
 console.log(JSON.stringify({ type: 'summary', checks, failures, result: 'passed', viewport_widths: [1440, 390], machine_connection: false }));
} catch (error) {
 if (active_page && !active_page.isClosed()) {
  await Bun.write('browser-failure.html', await active_page.content()).catch(() => undefined);
  await active_page.screenshot({ path: 'browser-failure.png', fullPage: true }).catch(() => undefined);
 }
 console.error(JSON.stringify({ type: 'error', checks, failures, message: String(error) }));
 throw error;
} finally { await browser?.close(); await server.stop(true); }
