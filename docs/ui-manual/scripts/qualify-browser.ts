import {chromium} from 'playwright-core';
import {resolve,sep} from 'node:path';
import {readdir} from 'node:fs/promises';
if(!process.env.NI_BUILD_REMOTE_JOB)throw new Error('Use the remote whole-job route.');
const manual_root=resolve('docs/ui-manual/_site');const preview_root=resolve('web/dist');
const servers=[{root:manual_root,port:4328},{root:preview_root,port:18474}].map(({root,port})=>Bun.serve({hostname:'127.0.0.1',port,async fetch(request){const url=new URL(request.url);let path=resolve(root,'.'+decodeURIComponent(url.pathname));if(path!==root&&!path.startsWith(root+sep))return new Response('Forbidden',{status:403});if(url.pathname.endsWith('/'))path=resolve(path,'index.html');const file=Bun.file(path);const headers=new Headers();if(request.headers.get('origin')==='http://127.0.0.1:18474')headers.set('Access-Control-Allow-Origin','http://127.0.0.1:18474');return await file.exists()?new Response(file,{headers}):new Response('Missing',{status:404});}}));
const browser=await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,env:{...process.env,HOME:'/home/arthur'},args:['--disable-dev-shm-usage']});
let page:import('playwright-core').Page|undefined;let checks=0;const errors:string[]=[];const requests=new Set<string>();
try{
 const context=await browser.newContext({viewport:{width:1500,height:1000}});page=await context.newPage();
 page.on('pageerror',error=>errors.push(error.message));
 page.on('response',response=>{if(response.status()>=400)errors.push('HTTP '+response.status()+' '+response.url());});
 await context.route('**/*',route=>{const url=new URL(route.request().url());if(url.hostname!=='127.0.0.1'){errors.push('External resource '+url.href);return route.abort();}return route.continue();});
 // Pages may be nested (pages/components/<kind>/), so walk the built tree and keep every folder that holds an index.html.
 const built_page_paths=async(relative:string):Promise<string[]>=>{const found:string[]=[];for(const entry of await readdir(manual_root+relative,{withFileTypes:true})){if(!entry.isDirectory())continue;const child=relative+'/'+entry.name;if(await Bun.file(manual_root+child+'/index.html').exists())found.push(child+'/');found.push(...await built_page_paths(child));}return found;};
 const paths=['/',...await built_page_paths('/pages')];
 await page.goto('http://127.0.0.1:4328/pages/icons/');
 if(await page.locator('.icon-tile img').first().evaluate(image=>getComputedStyle(image).backgroundColor)!=='rgba(0, 0, 0, 0)')throw new Error('Icon catalogue backing obscures monochrome strokes');checks++;
 await page.goto('http://127.0.0.1:4328/');
 const navigation_paths=await page.locator('.nav-group a').evaluateAll(links=>links.map(link=>new URL((link as HTMLAnchorElement).href).pathname));
 if(paths.some(path=>!navigation_paths.includes(path))||navigation_paths.some(path=>!paths.includes(path)))throw new Error('Manual navigation and built page inventory differ');checks++;
 for(const width of [1500,390]){
  await page.setViewportSize({width,height:width===390?844:1000});
  for(const path of paths){
   const response=await page.goto('http://127.0.0.1:4328'+path);if(response?.status()!==200)throw new Error('Page failed '+path);
   await page.locator('article h1').waitFor();
   await page.evaluate(async()=>{const images=[...document.querySelectorAll<HTMLImageElement>('article img')];images.forEach(image=>{image.loading='eager'});await Promise.all(images.map(image=>image.complete?Promise.resolve():new Promise(done=>{image.addEventListener('load',done,{once:true});image.addEventListener('error',done,{once:true})})))});
   const issues=await page.evaluate(()=>({overflow:document.documentElement.scrollWidth>window.innerWidth,missing:[...document.querySelectorAll('article img')].filter(image=>!(image as HTMLImageElement).complete||(image as HTMLImageElement).naturalWidth===0).map(image=>(image as HTMLImageElement).src),headings:document.querySelectorAll('h1').length,links:[...document.querySelectorAll<HTMLAnchorElement>('a[href]')].filter(link=>!link.closest('#page-contents')).map(link=>link.href)}));
   if(issues.overflow||issues.missing.length||issues.headings!==1)throw new Error(path+' '+JSON.stringify({overflow:issues.overflow,missing:issues.missing,headings:issues.headings}));
   for(const link of issues.links){const url=new URL(link);if(url.origin==='http://127.0.0.1:4328')requests.add(url.href);}
   checks++;
   if(['/','/pages/first-screen/','/pages/icons/','/pages/layout/','/pages/component-number_input/','/pages/printer-tour/'].includes(path))await page.screenshot({path:`manual-${width}-${path.split('/').filter(Boolean).at(-1)??'home'}.png`,fullPage:true});
  }
 }
 for(const href of requests){const response=await context.request.get(href);if(response.status()!==200)throw new Error('Broken link '+href+' HTTP '+response.status());const url=new URL(href);if(url.hash){const markup=await response.text();const fragment=decodeURIComponent(url.hash.slice(1));if(!markup.includes('id="'+fragment+'"'))throw new Error('Broken anchor '+href);}checks++;}
 await page.goto('http://127.0.0.1:4328/pages/layout/');await page.getByRole('button',{name:'Sections',exact:true}).click();
 await page.getByRole('searchbox',{name:'Find a topic'}).fill('temperature');
 if(!await page.locator('#search-status').textContent())throw new Error('Search status missing');checks++;
 await page.getByRole('searchbox',{name:'Find a topic'}).fill('');await page.keyboard.press('Escape');
 if(await page.locator('#sidebar').evaluate(element=>element.classList.contains('open')))throw new Error('Mobile navigation did not close');checks++;
 await page.context().grantPermissions(['clipboard-read','clipboard-write']);await page.getByRole('button',{name:'Copy code example'}).first().click();if(!await page.evaluate(()=>navigator.clipboard.readText()))throw new Error('Copy button produced no text');checks++;
 const figure=page.locator('article img').first();await figure.focus();await page.keyboard.press('Enter');await page.locator('#image-viewer[open]').waitFor();await page.keyboard.press('Escape');if(await page.locator('#image-viewer').evaluate(element=>(element as HTMLDialogElement).open))throw new Error('Image Escape failed');checks++;
 for(const close of ['button','image','backdrop']){await figure.click();const dialog=page.locator('#image-viewer');await dialog.locator('img').waitFor();if(close==='button')await dialog.getByRole('button',{name:'Close illustration'}).click();else if(close==='image')await dialog.locator('img').click();else await dialog.click({position:{x:2,y:2}});if(await dialog.evaluate(element=>(element as HTMLDialogElement).open))throw new Error('Image close failed: '+close);checks++;}
 await page.getByLabel('Gap',{exact:true}).evaluate(input=>{(input as HTMLInputElement).value='20';input.dispatchEvent(new Event('input',{bubbles:true}));});if(!await page.locator('.lab output').textContent().then(text=>text?.includes('20px')))throw new Error('Flex model did not update');checks++;
 // Test complete learning packages through the actual browser importer and runtime.
 if (process.env.MANUAL_ONLY !== '1') {
 await page.goto('http://127.0.0.1:18474/?display=esp-square');await page.getByRole('button',{name:'Setup',exact:true}).click();
 for(const name of ['hello','navigation','settings','local-editor','status','component-lab']){
  await page.getByText('Load from a permitted web origin',{exact:true}).click();
  await page.getByLabel('Package directory URL',{exact:true}).fill('http://127.0.0.1:4328/examples/'+name+'/');
  await page.getByRole('button',{name:'Import URL',exact:true}).click();
  const surface=page.locator('.runtime-surface');
  const expected:{[key:string]:string}={hello:'Hello, workshop',navigation:'Workshop','local-editor':'Draft temperature',status:'Local status example',settings:'Settings example','component-lab':'Component laboratory · LOCAL DEMO'};
  await surface.getByText(expected[name]!,{exact:true}).waitFor();checks++;
  if(name==='hello'){await surface.getByRole('button',{name:'Mark ready',exact:true}).click();await surface.getByText('Ready',{exact:true}).waitFor();checks++;}
  if(name==='navigation'){await surface.getByRole('button',{name:'Prepare',exact:true}).click();await surface.getByText('Preparation tools',{exact:true}).waitFor();await surface.getByRole('button',{name:'Back',exact:true}).click();await surface.getByText('Workshop',{exact:true}).waitFor();checks++;}
  if(name==='local-editor'){const editor=surface.getByRole('spinbutton');const entry=page.locator('.entry-screen');const entry_key=(label:string)=>entry.getByRole('button',{name:label,exact:true});await editor.focus();await editor.press('Enter');await entry.waitFor({state:'visible'});
   // Scan mode: encoder keys (captured once focus leaves the field) reach Del, then mouse clicks pick a group and a digit.
   await entry.locator('.entry-title').click();for(let i=0;i<3;i++)await page.keyboard.press('ArrowUp');for(let i=0;i<4;i++)await page.keyboard.press('Enter');for(let i=0;i<3;i++)await page.keyboard.press('ArrowDown');
   for(const digit of '217'){await entry_key(['123','456','789'].find(list=>list.includes(digit))!).click();await entry_key(digit).click();}
   await entry_key('Done').click();await entry.waitFor({state:'hidden'});await surface.getByText('217 °C',{exact:true}).waitFor();checks++;}
  if(name==='settings'){await surface.getByRole('button',{name:'Wi-Fi',exact:true}).click();await surface.getByRole('button',{name:'Scan for networks',exact:true}).waitFor();await surface.getByRole('button',{name:'Back',exact:true}).click();await surface.getByText('Settings example',{exact:true}).waitFor();checks++;}
  if(name==='component-lab'){await surface.locator('[data-node-id=mark]').waitFor();await page.waitForFunction(()=>document.querySelector<HTMLElement>('[data-node-id=mark]')?.style.maskImage.includes('blob:'));checks++;}
  await page.screenshot({path:'example-'+name+'.png',fullPage:true});
  // The disclosure stays open; close it before selecting the next package.
  await page.getByText('Load from a permitted web origin',{exact:true}).click();
 }
 }
 if(errors.length)throw new Error(errors.join('\n'));
 console.log(JSON.stringify({type:'summary',pages:paths.length,widths:2,checks,links:requests.size,result:'passed'}));await context.close();
}catch(error){if(page&&!page.isClosed()){await Bun.write('manual-failure.html',await page.content());await page.screenshot({path:'manual-failure.png',fullPage:true});}throw error;}finally{await browser.close();for(const server of servers)await server.stop(true);}
