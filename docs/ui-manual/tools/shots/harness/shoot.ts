import { chromium } from 'playwright-core';
import { resolve, sep } from 'node:path';
if (!process.env.NI_BUILD_REMOTE_JOB) throw new Error('Use the remote whole-job runner.');
const root = resolve('shots-dist'), output = resolve(process.argv[2] ?? 'shots-output');
const server = Bun.serve({ hostname: '127.0.0.1', port: 18792, async fetch(request) { const pathname = decodeURIComponent(new URL(request.url).pathname); const path = resolve(root, '.' + (pathname === '/' ? '/index.html' : pathname)); if (!path.startsWith(root + sep)) return new Response('Forbidden', { status: 403 }); const file = Bun.file(path); return await file.exists() ? new Response(file) : new Response('Not found', { status: 404 }); } });
const browser = await chromium.launch({ executablePath: '/snap/bin/chromium', headless: true, env: { ...process.env, HOME: '/home/arthur' }, args: ['--disable-dev-shm-usage'] });
interface ManifestShot { name: string; kind: string; id: string; theme: string; width: number; height: number; shape: 'rect' | 'round'; after: Record<string, unknown>[] }
const manifest: ManifestShot[] = await Bun.file(root + '/manifest.json').json();
const report: unknown[] = [];
let done = 0;
try {
  for (const shot of manifest) {
    const context = await browser.newContext({ viewport: { width: shot.width + 200, height: shot.height + 200 }, deviceScaleFactor: 1 });
    const page = await context.newPage(); const console_errors: string[] = [], page_errors: string[] = [], http_errors: string[] = [];
    page.on('console', m => { if (m.type() === 'error' || m.type() === 'warning') console_errors.push(m.type() + ': ' + m.text()); });
    page.on('pageerror', e => page_errors.push(e.message));
    page.on('response', r => { if (r.status() >= 400) http_errors.push(r.status() + ' ' + r.url()); });
    await page.goto('http://127.0.0.1:18792/index.html'); await page.waitForFunction(() => (window as unknown as { shoot_ready?: boolean }).shoot_ready === true);
    const result = await page.evaluate(([n, t, w, h, sh, a]) => window.shoot(n as string, t as string, w as number, h as number, sh as 'rect' | 'round', a as Record<string, unknown>[]), [shot.name, shot.theme, shot.width, shot.height, shot.shape, shot.after] as const).catch(e => ({ harness_error: String(e) })) as Record<string, unknown>;
    const file = `${output}/${shot.kind}/${shot.id}.png`;
    await page.locator('#stage').screenshot({ path: file });
    report.push({ kind: shot.kind, id: shot.id, file, result, console_errors, page_errors, http_errors });
    await context.close();
    done++;
    await Bun.write(output + '/progress.json', JSON.stringify({ done, total: manifest.length }));
  }
} finally { await browser.close(); server.stop(true); }
await Bun.write(output + '/report.json', JSON.stringify(report, null, 1));
const problems = (report as any[]).filter(r => r.result.harness_error || r.result.renderer_errors?.length || r.result.diagnostics?.length || r.result.step_errors?.length || r.page_errors.length || r.http_errors.length);
console.log(JSON.stringify({ shots: report.length, with_problems: problems.length, problems: problems.map((r: any) => ({ kind: r.kind, id: r.id, harness_error: r.result.harness_error, renderer_errors: r.result.renderer_errors, diagnostics: r.result.diagnostics, step_errors: r.result.step_errors, page_errors: r.page_errors, http_errors: r.http_errors })) }));
