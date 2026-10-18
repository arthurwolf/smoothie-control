// External
import {chromium, type Page} from 'playwright-core';
import {resolve, sep} from 'node:path';

if (!process.env.NI_BUILD_REMOTE_JOB) throw new Error('Use the remote whole-job route.');
const root = resolve('docs/ui-manual/_site');
const origin = 'http://127.0.0.1:49328';
const guides = [
 {page:'screen-anatomy', asset:'exploded-page', height:1000, heading:'A page pulled apart: components and structure'},
 {page:'layout', asset:'layout-budget', height:770, heading:'Where the pixels go'},
 {page:'component-library', asset:'component-expansion', height:870, heading:'From one authored node to primitive parts'},
 {page:'state', asset:'editor-lifetime', height:810, heading:'Follow an edit through its lifetime'},
 {page:'variants', asset:'variant-tournament', height:850, heading:'A selection tournament'},
 {page:'packages', asset:'activation-cutaway', height:870, heading:'The activation boundary, opened up'},
];
const server = Bun.serve({hostname:'127.0.0.1', port:49328, async fetch(request) {
 const url = new URL(request.url);
 let path = resolve(root, '.' + decodeURIComponent(url.pathname));
 if (path !== root && !path.startsWith(root + sep)) return new Response('Forbidden', {status:403});
 if (url.pathname.endsWith('/')) path = resolve(path, 'index.html');
 const file = Bun.file(path);
 return await file.exists() ? new Response(file) : new Response('Missing', {status:404});
}});
const errors: string[] = [];
const links = new Set<string>();
let checks = 0;
let page: Page | undefined;
let browser: Awaited<ReturnType<typeof chromium.launch>> | undefined;
try {
 browser = await chromium.launch({executablePath:'/snap/bin/chromium', headless:true,
  env:{...process.env, HOME:'/home/arthur'}, args:['--disable-dev-shm-usage']});
 const context = await browser.newContext({viewport:{width:1500, height:1000}});
 await context.route('**/*', route => {
  if (new URL(route.request().url()).origin !== origin) {
   errors.push('Unexpected external request: ' + route.request().url());
   return route.abort();
  }
  return route.continue();
 });
 page = await context.newPage();
 page.on('pageerror', error => errors.push(error.message));
 page.on('response', response => {if (response.status() >= 400) errors.push('HTTP ' + response.status() + ' ' + response.url());});
 for (const width of [1500, 390]) {
  await page.setViewportSize({width, height:width === 390 ? 844 : 1000});
  for (const route of ['/', '/pages/first-screen/', '/pages/troubleshooting/', '/pages/two-screen-menu/']) {
   await page.goto(origin + route);
   await page.waitForFunction(() => [...document.querySelectorAll<HTMLImageElement>('article img')].every(image => image.complete && image.naturalWidth > 0));
   const issues = await page.evaluate(() => ({
    overflow:document.documentElement.scrollWidth > innerWidth,
    headings:document.querySelectorAll('h1').length,
    unlabelled:[...document.querySelectorAll<HTMLImageElement>('article img')].filter(image => !image.alt.trim()).length,
    links:[...document.querySelectorAll<HTMLAnchorElement>('article a[href]')].map(link => link.href),
   }));
   if (issues.overflow || issues.headings !== 1 || issues.unlabelled) throw new Error(route + ': ' + JSON.stringify(issues));
   for (const href of issues.links) if (new URL(href).origin === origin) links.add(href);
   const page_name = route === '/' ? 'home' : route.split('/')[2];
   await page.screenshot({path:`infographic-page-${width}-${page_name}.png`, fullPage:true});
   if (route === '/') await page.getByRole('heading', {name:'Find what you need', exact:true}).waitFor();
   else if (route === '/pages/first-screen/') {
    await page.getByRole('heading', {name:'Try the finished screen first', exact:true}).waitFor();
    const diagram = page.locator('article img[src$="/first-screen-loop.svg"]');
    await diagram.focus();
    await page.keyboard.press('Enter');
    await page.locator('#image-viewer[open]').waitFor();
    await page.keyboard.press('Escape');
    if (await page.locator('#image-viewer').evaluate(dialog => (dialog as HTMLDialogElement).open)) throw new Error('First-screen viewer did not close');
   }
   checks++;
  }
  for (const guide of guides) {
   const response = await page.goto(origin + '/pages/' + guide.page + '/');
   if (response?.status() !== 200) throw new Error('Page failed: ' + guide.page);
   await page.getByRole('heading', {name:guide.heading, exact:true}).waitFor();
   const diagram = page.locator('article img[src$="/' + guide.asset + '.svg"]');
   await diagram.scrollIntoViewIfNeeded();
   await page.waitForFunction(() => [...document.querySelectorAll<HTMLImageElement>('article img')].every(image => image.complete && image.naturalWidth > 0));
   const issues = await page.evaluate(() => ({
    overflow:document.documentElement.scrollWidth > innerWidth,
    headings:document.querySelectorAll('h1').length,
    unlabelled:[...document.querySelectorAll<HTMLImageElement>('article img')].filter(image => !image.alt.trim()).length,
    links:[...document.querySelectorAll<HTMLAnchorElement>('a[href]')].filter(link => !link.closest('#page-contents')).map(link => link.getAttribute('href')!),
   }));
   if (issues.overflow || issues.headings !== 1 || issues.unlabelled) throw new Error(guide.page + ': ' + JSON.stringify(issues));
   for (const href of issues.links) {
    const link = new URL(href, page.url());
    // Jekyll's configured canonical origin is the installed manual's origin.
    if (link.origin === 'http://127.0.0.1:4328') link.host = '127.0.0.1:49328';
    if (link.origin === origin) links.add(link.href);
   }
   await page.screenshot({path:`infographic-page-${width}-${guide.page}.png`, fullPage:true});
   await page.screenshot({path:`infographic-viewport-${width}-${guide.page}.png`});
   await diagram.focus();
   await page.keyboard.press('Enter');
   await page.locator('#image-viewer[open]').waitFor();
   if (!await page.locator('#image-viewer img').evaluate(image => (image as HTMLImageElement).naturalWidth === 1100)) throw new Error('Viewer did not load full vector: ' + guide.asset);
   await page.keyboard.press('Escape');
   if (await page.locator('#image-viewer').evaluate(dialog => (dialog as HTMLDialogElement).open)) throw new Error('Viewer did not close');
   checks += 3;
  }
 }
 for (const href of links) {
  const response = await context.request.get(href);
  if (response.status() !== 200) throw new Error('Broken link: ' + href);
  const fragment = new URL(href).hash.slice(1);
  if (fragment && !(await response.text()).includes('id="' + decodeURIComponent(fragment) + '"')) throw new Error('Broken anchor: ' + href);
  checks++;
 }
 // Separate native-resolution captures make clipping and typography reviewable.
 for (const guide of guides) {
  await page.setViewportSize({width:1100, height:guide.height});
  await page.goto(origin + '/assets/diagrams/' + guide.asset + '.svg');
  await page.locator('svg').waitFor();
  const clipped = await page.evaluate(() => [...document.querySelectorAll<SVGGraphicsElement>('svg text')].filter(text => {
   const box = text.getBBox();
   const svg = text.ownerSVGElement!;
   return box.x < 0 || box.y < 0 || box.x + box.width > svg.viewBox.baseVal.width || box.y + box.height > svg.viewBox.baseVal.height;
  }).map(text => text.textContent));
  if (clipped.length) throw new Error('Clipped SVG labels: ' + guide.asset + ' ' + clipped.join(', '));
  await page.screenshot({path:'infographic-vector-' + guide.asset + '.png'});
  checks++;
 }
 if (errors.length) throw new Error(errors.join('\n'));
 console.log(JSON.stringify({type:'summary', pages:guides.length + 4, widths:[1500,390], vectors:guides.length, checks, links:links.size, result:'passed'}));
 await context.close();
} catch (error) {
 if (page && !page.isClosed()) await page.screenshot({path:'infographic-failure.png', fullPage:true});
 throw error;
} finally {
 await browser?.close();
 await server.stop(true);
}
