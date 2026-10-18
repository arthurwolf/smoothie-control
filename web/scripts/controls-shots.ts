import { chromium } from 'playwright-core';
import { resolve, sep } from 'node:path';
// Exercises the web controls card in a real browser: screenshots per scheme (desktop and 390px), highlight
// classes for pointer and keyboard presses, persistence, collapse, and engine reaction (focus / back).
// Remote-only, like the other qualification scripts.
if (!process.env.NI_BUILD_REMOTE_JOB) throw new Error('Use the remote whole-job runner.');
const root = resolve('web/dist');
const server = Bun.serve({ hostname: '127.0.0.1', port: 18477, async fetch(request) { const pathname = decodeURIComponent(new URL(request.url).pathname); const path = resolve(root, '.' + (pathname === '/' ? '/index.html' : pathname)); if (!path.startsWith(root + sep)) return new Response('Forbidden', { status: 403 }); const file = Bun.file(path); return await file.exists() ? new Response(file) : new Response('Not found', { status: 404 }); } });
const browser = await chromium.launch({ executablePath: '/snap/bin/chromium', headless: true, env: { ...process.env, HOME: '/home/arthur' }, args: ['--disable-dev-shm-usage'] });
const checks: { name: string; ok: boolean; detail?: string }[] = [];
const check = (name: string, ok: boolean, detail?: string): void => { checks.push({ name, ok, ...(detail === undefined ? {} : { detail }) }); };
try {
 const context = await browser.newContext({ viewport: { width: 1280, height: 800 } });
 const page = await context.newPage();
 const errors: string[] = [];
 page.on('pageerror', e => errors.push(e.message));
 page.on('console', m => { if (m.type() === 'error' && !m.text().includes('404')) errors.push(m.text()); });
 await page.goto('http://127.0.0.1:18477/?display=esp-square&zoom=actual');
 await page.getByRole('button', { name: 'Printer demo', exact: true }).click();
 await page.waitForFunction(() => document.querySelector('.runtime-surface [data-node-id=n2]')?.textContent === 'Printer status');
 const lit = async (label: string): Promise<boolean> => (await page.locator('.control-key', { hasText: label }).first().getAttribute('class'))!.includes('is-lit');
 const focus_id = async (): Promise<string> => page.evaluate(() => document.querySelector<HTMLElement>('.runtime-scene [data-node-id][tabindex="0"]')?.dataset.nodeId ?? '');
 const scheme_button = (label: string) => page.locator('.scheme-switch button', { hasText: label });

 // Default scheme and persistence.
 check('default scheme is encoder', (await page.locator('.controls-current').textContent())?.trim() === 'Encoder');
 await page.screenshot({ path: 'controls-encoder-desktop.png' });
 const card_box = await page.locator('.controls-card').boundingBox();
 check('card sits at the bottom right', card_box !== null && card_box.x + card_box.width > 1280 - 24 && card_box.y + card_box.height > 800 - 24, JSON.stringify(card_box));

 // Encoder keyboard: ArrowDown rotates clockwise (focus_next), key lights while held.
 const before = await focus_id();
 await page.keyboard.down('ArrowDown');
 check('encoder: ArrowDown lights the Turn right key', await lit('Turn right'));
 await page.keyboard.up('ArrowDown');
 await page.waitForTimeout(150);
 check('encoder: ArrowDown moved focus', (await focus_id()) !== before, `${before} -> ${await focus_id()}`);
 check('encoder: key unlit after release', !(await lit('Turn right')));
 const scrolled = await page.evaluate(() => window.scrollY);
 await page.keyboard.press('ArrowDown');
 check('arrow key did not scroll the page', (await page.evaluate(() => window.scrollY)) === scrolled);

 // Pointer on the Click key lights it and releases.
 const click_key = page.locator('.control-key', { hasText: 'Click' }).first();
 const click_box = (await click_key.boundingBox())!;
 await page.mouse.move(click_box.x + click_box.width / 2, click_box.y + click_box.height / 2);
 await page.mouse.down();
 check('encoder: pointer press lights Click', await lit('Click'));
 await page.mouse.up();
 await page.waitForTimeout(150);
 check('encoder: Click unlit after release', !(await lit('Click')));

 // Screen changed by activate? Use Back from wherever we are and keep going; the page must stay alive.
 await page.keyboard.press('Escape');

 // Dial: wheel over it produces detents (cw/ccw flash) and rotates the knob.
 const dial_box = (await page.locator('.encoder-dial').boundingBox())!;
 const angle_before = await page.locator('.dial-knob').getAttribute('style');
 await page.mouse.move(dial_box.x + dial_box.width / 2, dial_box.y + dial_box.height / 2);
 await page.mouse.wheel(0, 120);
 await page.waitForTimeout(60);
 check('dial: wheel rotates the knob', (await page.locator('.dial-knob').getAttribute('style')) !== angle_before);

 // Persistence of the scheme across reload, collapse state.
 await scheme_button('Cross').click();
 await page.reload();
 await page.waitForFunction(() => !!document.querySelector('.controls-card'));
 check('scheme persisted across reload', (await page.locator('.controls-current').textContent())?.trim() === 'Cross');
 await page.getByRole('button', { name: 'Printer demo', exact: true }).click();
 await page.waitForFunction(() => document.querySelector('.runtime-surface [data-node-id=n2]')?.textContent === 'Printer status');
 await page.screenshot({ path: 'controls-cross-desktop.png' });
 await page.keyboard.down('ArrowLeft');
 check('cross: ArrowLeft lights Left key', await page.locator('.key-left').getAttribute('class').then(c => c!.includes('is-lit')));
 await page.keyboard.up('ArrowLeft');
 check('cross: ArrowUp lights Up key', await (async () => { await page.keyboard.down('ArrowUp'); const c = await page.locator('.key-up').getAttribute('class'); await page.keyboard.up('ArrowUp'); return c!.includes('is-lit'); })());

 // Two buttons: chord.
 await scheme_button('2 buttons').click();
 await page.screenshot({ path: 'controls-two-button-desktop.png' });
 await page.keyboard.down('ArrowRight');
 check('two_button: Next lit while held', await lit('Next'));
 await page.keyboard.down('Space');
 check('two_button: chord lights both keys and the chord key', (await lit('Next')) && (await lit('Click')) && (await page.locator('.chord-key').getAttribute('class'))!.includes('is-lit'));
 await page.keyboard.up('Space');
 await page.keyboard.up('ArrowRight');
 check('two_button: all unlit after chord release', !(await lit('Next')) && !(await lit('Click')));

 // Typing in a select must not be captured.
 await page.locator('#display-preset').focus();
 const display_before = await page.locator('#display-preset').inputValue();
 await page.keyboard.press('ArrowDown');
 check('select keeps arrow keys', (await page.locator('#display-preset').inputValue()) !== display_before);

 // Collapse.
 await page.locator('.controls-header').click();
 check('collapse hides the body', !(await page.locator('#controls-body').isVisible()));
 await page.screenshot({ path: 'controls-collapsed-desktop.png' });
 await page.locator('.controls-header').click();

 // Narrow viewport: default collapsed when nothing stored, and expanded card stays inside the viewport.
 const narrow = await (await browser.newContext({ viewport: { width: 390, height: 800 } })).newPage();
 await narrow.goto('http://127.0.0.1:18477/?display=esp-square');
 await narrow.waitForFunction(() => !!document.querySelector('.controls-card'));
 check('390px: card collapsed by default', !(await narrow.locator('#controls-body').isVisible()));
 await narrow.screenshot({ path: 'controls-collapsed-390.png' });
 await narrow.locator('.controls-header').click();
 for (const label of ['Encoder', 'Cross', '2 buttons']) {
  await narrow.locator('.scheme-switch button', { hasText: label }).click();
  const box = (await narrow.locator('.controls-card').boundingBox())!;
  check(`390px: ${label} card inside viewport`, box.x >= 0 && box.x + box.width <= 390, JSON.stringify(box));
  check(`390px: ${label} no horizontal page scroll`, await narrow.evaluate(() => document.documentElement.scrollWidth <= 390));
  await narrow.screenshot({ path: `controls-${label.replace(' ', '-')}-390.png` });
 }
 check('no page errors', errors.length === 0, errors.join('; '));
} finally { await browser.close(); server.stop(true); }
await Bun.write('controls-shots-report.json', JSON.stringify(checks, null, 1));
console.log(JSON.stringify(checks));
if (checks.some(item => !item.ok)) process.exit(1);
