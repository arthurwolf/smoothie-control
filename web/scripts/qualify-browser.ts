import { chromium } from 'playwright-core';
import { resolve, sep } from 'node:path';
import { fixture_module } from '../../packages/plugins/src/test/fixture-module';

/** Run against a compiled tree inside the remote qualification job only. */
if (!process.env.NI_BUILD_REMOTE_JOB) throw new Error('Run browser qualification through ni-build.');
const root = resolve('web/dist');
const server = Bun.serve({ hostname: '127.0.0.1', port: 18473, async fetch(request) {
 const pathname = decodeURIComponent(new URL(request.url).pathname); const path = resolve(root, `.${pathname === '/' ? '/index.html' : pathname}`);
 if (!path.startsWith(root + sep)) return new Response('Forbidden', { status: 403 });
 const file = Bun.file(path); return await file.exists() ? new Response(file) : new Response('Not found', { status: 404 });
} });
let browser: Awaited<ReturnType<typeof chromium.launch>> | undefined;
let active_page: import('playwright-core').Page | undefined;
const launch = async () => await chromium.launch({ executablePath: '/snap/bin/chromium', headless: true, env: { ...process.env, HOME: '/home/arthur' }, args: ['--disable-dev-shm-usage'] });
const failures: string[] = []; let checks = 0;
function check(condition: boolean, message: string): void { checks++; if (!condition) throw new Error(message); }
try {
 browser = await launch();
 const context = await browser.newContext({ viewport: { width: 1440, height: 1000 } });
 const page = await context.newPage(); active_page = page; page.on('pageerror', error => failures.push(error.message)); page.on('console', message => { if (message.type() === 'error') failures.push(`console: ${message.text()} ${message.location().url}`); });
 const requests: string[] = []; page.on('request', request => requests.push(request.url()));
 await page.goto('http://127.0.0.1:18473/'); await page.getByRole('button',{name:'Setup',exact:true}).click(); await page.getByRole('heading', { name: 'Package setup' }).waitFor();
 check(await page.getByText('Your panel, any display.', { exact: true }).isVisible(), 'Empty package state missing');
 check(await page.getByText('Disconnected', { exact: true }).isVisible(), 'Browser connected without permission');
 check(!(await page.locator('body').innerText()).includes('Invalid PrimeUI License'), 'Selected UI dependency requires an unavailable license');
 await page.getByLabel('Theme', { exact: true }).selectOption('blueprint-dark');
 await page.waitForFunction(() => document.documentElement.dataset.theme === 'blueprint-dark');
 await page.reload(); await page.waitForFunction(() => document.documentElement.dataset.theme === 'blueprint-dark'); checks++;
 const screen = 'schema_version: "0.1"\nid: synthetic-browser-test\nroot:\n  id: root\n  kind: container\n  layout: {direction: column, width: {percent: 100}, height: {percent: 100}}\n  children:\n    - id: test-label\n      kind: text\n      text: Synthetic browser qualification\n      layout: {height: 40}\n    - id: test-edit\n      kind: text_input\n      value: initial\n      a11y: {label: Synthetic text input}\n      max_length: 32\n      layout: {height: 40}\n    - id: test-plugin\n      kind: button\n      text: Synthetic plugin trap\n      a11y: {label: Synthetic plugin trap}\n      layout: {height: 40}\n      events:\n        activate:\n          - {kind: run_plugin, plugin_id: synthetic-trap, entry: main}\n';
 const bytes = new TextEncoder().encode(screen); const digest = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
 const sha = [...digest].map(value => value.toString(16).padStart(2, '0')).join('');
 const guest = fixture_module({ trap_init: true });
 const guest_digest = new Uint8Array(await crypto.subtle.digest('SHA-256', guest.slice().buffer));
 const guest_sha = [...guest_digest].map(value => value.toString(16).padStart(2, '0')).join('');
 const manifest = `schema_version: "0.1"\npackage_id: synthetic-browser-test\npackage_version: "1.0.0"\nentry_screen: test.yaml\nfiles:\n  - path: test.yaml\n    byte_length: ${bytes.length}\n    sha256: "${sha}"\n    media_type: application/yaml\n  - path: trap.wasm\n    byte_length: ${guest.length}\n    sha256: "${guest_sha}"\n    media_type: application/wasm\nplugins:\n  - id: synthetic-trap\n    wasm_path: trap.wasm\n    permissions: []\n    limits: {}\n`;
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
 await page.reload(); await page.getByRole('button',{name:'Setup',exact:true}).click(); await page.getByRole('button', { name: 'Select stored interface', exact: true }).waitFor();
 check(await page.getByText('Your panel, any display.', { exact: true }).isVisible(), 'Reload silently started stored content');
 await page.getByRole('button', { name: 'Select stored interface', exact: true }).click();
 await page.getByText('Synthetic browser qualification', { exact: true }).waitFor(); checks++;
 check(requests.every(url => url.startsWith('http://127.0.0.1:18473/')), 'Application made an unsolicited external request');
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
