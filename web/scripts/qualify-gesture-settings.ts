import {qualify_customization} from './gesture-customization-checks';
import {chromium,type Page} from 'playwright-core';
import {resolve,sep} from 'node:path';
if(!process.env.NI_BUILD_REMOTE_JOB)throw Error('Use isolated ni-build qualification.');
const root=resolve('web/dist');
const server=Bun.serve({hostname:'127.0.0.1',port:0,async fetch(request){const path=resolve(root,'.'+(new URL(request.url).pathname==='/'?'/index.html':new URL(request.url).pathname));if(!path.startsWith(root+sep))return new Response('Forbidden',{status:403});const file=Bun.file(path);return await file.exists()?new Response(file):new Response('Missing',{status:404});}});
const browser=await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,args:['--disable-dev-shm-usage']});
let page:Page|undefined;const failures:string[]=[];let checks=0;
function check(value:boolean,message:string):void{checks++;if(!value)throw Error(message);}
async function wait_for_scene():Promise<void>{
 try{await page!.locator('.runtime-scene [data-node-id]').first().waitFor();}
 catch(error){
  const state=await page!.evaluate(()=>({
   title:document.title,
   footer:document.querySelector('.workspace-footer')?.textContent?.trim(),
   notices:Array.from(document.querySelectorAll('[role="alert"],[role="status"]')).map(node=>node.textContent?.trim()).filter(Boolean),
   scene:document.querySelector('.runtime-scene')?.textContent?.trim(),
   controls:Array.from(document.querySelectorAll('button')).map(button=>({label:button.getAttribute('aria-label')??button.textContent?.trim(),disabled:button.disabled})).slice(0,20)
  }));
  throw Error(`Demo screen did not render: ${JSON.stringify(state)}; cause=${String(error)}`);
 }
}
try{
 const context=await browser.newContext({viewport:{width:1440,height:1000},acceptDownloads:true});page=await context.newPage();page.on('pageerror',error=>failures.push(error.message));page.on('request',request=>{if(new URL(request.url()).origin!==server.url.origin)failures.push('Unexpected network request '+request.url());});
 await page.goto(server.url.href);await page.getByRole('button',{name:'Setup',exact:true}).click();const panel=page.getByRole('region',{name:'Special presses'});await panel.getByLabel('Long press (ms)',{exact:true}).waitFor();
 check(await panel.getByLabel('Long press (ms)',{exact:true}).inputValue()==='650','Default long timing');
 const scheme=panel.getByLabel('Control scheme',{exact:true});
 await panel.getByLabel('Long press (ms)',{exact:true}).fill('349');
 await scheme.selectOption('cross');
 await panel.getByRole('alert').waitFor();
 check(await scheme.inputValue()==='two_button','Invalid timing leaves the original scheme selected');
 check(await panel.getByLabel('Long press (ms)',{exact:true}).inputValue()==='349','Rejected scheme change keeps the unsaved timing');
 await panel.getByLabel('Long press (ms)',{exact:true}).fill('900');await panel.getByText('Button preferences save automatically',{exact:true}).waitFor();
 await panel.getByText('Click / Enter',{exact:true}).first().click();
 await panel.getByLabel('Click / Enter double press',{exact:true}).first().selectOption('home');await panel.getByText('Button preferences save automatically',{exact:true}).waitFor();
 await panel.getByText('Test special presses safely',{exact:true}).click();const test_button=panel.getByRole('button',{name:'Click / Enter',exact:true});await test_button.scrollIntoViewIfNeeded();await test_button.focus();
 await page.keyboard.press('Enter');await panel.getByText('enter single: Ordinary single press',{exact:true}).waitFor();checks++;
 await page.keyboard.press('Enter');await page.keyboard.press('Enter');await page.keyboard.press('Enter');await panel.getByText('enter triple: Special-press help',{exact:true}).waitFor();checks++;
 // A fourth press inside the click gap intentionally belongs to the consumed triple sequence.
 // Reset the diagnostic sandbox before testing an independent long sequence.
 await panel.getByRole('button',{name:'Clear tester',exact:true}).click();await test_button.focus();
 await page.keyboard.down('Enter');await panel.getByText('enter long: Contextual actions',{exact:true}).waitFor();await page.keyboard.up('Enter');checks++;
 await panel.getByRole('heading',{name:'Special presses',exact:true}).scrollIntoViewIfNeeded();await page.screenshot({path:'gesture-settings-desktop.png',fullPage:true});await panel.screenshot({path:'gesture-settings-desktop-panel.png'});
 await page.reload();await page.getByRole('button',{name:'Setup',exact:true}).click();await panel.getByLabel('Long press (ms)',{exact:true}).waitFor();check(await panel.getByLabel('Long press (ms)',{exact:true}).inputValue()==='900','Reload lost saved timing');await panel.getByText('Click / Enter',{exact:true}).first().click();check(await panel.getByLabel('Click / Enter double press',{exact:true}).first().inputValue()==='home','Reload lost saved binding');
 await panel.getByLabel('Control scheme',{exact:true}).selectOption('encoder');await panel.getByText('Button preferences save automatically',{exact:true}).waitFor();check(await panel.getByLabel('Long press (ms)',{exact:true}).inputValue()==='650','Scheme settings leaked');
 await page.setViewportSize({width:390,height:844});await panel.getByRole('heading',{name:'Special presses',exact:true}).scrollIntoViewIfNeeded();await panel.screenshot({path:'gesture-settings-mobile-panel.png'});await page.screenshot({path:'gesture-settings-mobile.png',fullPage:true});check(await page.evaluate(()=>document.documentElement.scrollWidth<=390),'Mobile horizontal overflow');
 await page.setViewportSize({width:1440,height:1000});
  await panel.getByLabel('Control scheme',{exact:true}).selectOption('two_button');await panel.locator('summary').filter({hasText:'Next'}).first().waitFor();await panel.getByText('Button preferences save automatically',{exact:true}).waitFor();
 await page.getByRole('button',{name:'Load 3D printer demo',exact:true}).click();await wait_for_scene();
 await panel.getByText('Next',{exact:true}).first().click();await panel.getByLabel('Next long press',{exact:true}).selectOption('open_screen');
 const destination=panel.getByLabel('Next long press screen destination',{exact:true});await destination.waitFor();
 await page.waitForFunction(()=>document.querySelector('select[aria-label="Next long press screen destination"] option[value="temperature.yaml"]')!==null);
 await panel.getByText('Button preferences save automatically',{exact:true}).waitFor();
 check(await destination.locator('option[value="temperature.yaml"]').count()===1,'Screen destination picker omitted an authored screen');
 check(await destination.locator('option[value^="shared/gestures-v1/"]').count()===0,'Utility overlays leaked into screen destinations');
 await page.setViewportSize({width:390,height:844});await destination.scrollIntoViewIfNeeded();
 check(await page.evaluate(()=>document.documentElement.scrollWidth<=390),'Screen destination picker overflows a mobile viewport');
 await panel.screenshot({path:'gesture-settings-mobile-destination.png'});
 await destination.selectOption('temperature.yaml');await panel.getByText('Button preferences save automatically',{exact:true}).waitFor();
 check(await destination.inputValue()==='temperature.yaml','Screen destination picker did not retain its selected path');checks++;
 await page.getByRole('button',{name:'Screen graph',exact:true}).click();
 const graph=page.getByRole('dialog',{name:'Interface screen graph'});await graph.waitFor();
 await page.evaluate(()=>{const create_url=URL.createObjectURL.bind(URL);URL.createObjectURL=(blob)=>{if(blob instanceof Blob)(window as Window & {gesture_export_blob?:Blob}).gesture_export_blob=blob;return create_url(blob);};});
 const download_ready=page.waitForEvent('download');
 await graph.getByRole('button',{name:'Download YAML for temperature.yaml',exact:true}).click();
 const screen_download=await download_ready;
 check(screen_download.suggestedFilename()==='temperature.yaml','Screen YAML export used the wrong filename');
 const exported_yaml=await page.evaluate(async()=>{const blob=(window as Window & {gesture_export_blob?:Blob}).gesture_export_blob;if(!blob)throw Error('Screen YAML download did not create a Blob');return await blob.text();});
 const expected_yaml=await Bun.file('demos/3d-printer/temperature.yaml').text();
 check(exported_yaml===expected_yaml,'Screen YAML export did not preserve the exact admitted content bytes');
 await graph.getByRole('button',{name:'Close screen graph',exact:true}).click();
 await page.setViewportSize({width:1440,height:1000});
 const controls=page.getByRole('complementary',{name:'Simulated panel controls'});await controls.getByRole('button',{name:'2 buttons',exact:true}).click();
 await controls.locator('.key-click').click({clickCount:3});
 const help_title=page.locator('.runtime-scene [data-node-id="gesture_help_title"]');await help_title.waitFor();
 check((await page.locator('.runtime-scene').innerText()).includes('Home'),'Active custom binding absent from live help');
 const display_size=page.getByLabel('Display size',{exact:true});const panel_styles=page.getByRole('group',{name:'Panel style'});
 await page.locator('.runtime-scene').screenshot({path:'gesture-help-round.png'});checks++;
 await panel_styles.getByRole('button',{name:'Light',exact:true}).click();await page.waitForFunction(()=>document.querySelector('main.host-shell')?.getAttribute('data-theme')==='light');
 await page.locator('.runtime-scene').screenshot({path:'gesture-help-round-light.png'});
 await display_size.selectOption('144p');await page.locator('.runtime-scene [data-node-id="gesture_help_title"]').waitFor();
 check((await page.locator('.runtime-scene').innerText()).includes('Home'),'Compact rectangular help lost the active custom binding');
 await page.locator('.runtime-scene').screenshot({path:'gesture-help-compact-light.png'});
 await panel_styles.getByRole('button',{name:'Material',exact:true}).click();await page.waitForFunction(()=>document.querySelector('main.host-shell')?.getAttribute('data-theme')==='material-dark');
 await page.locator('.runtime-scene').screenshot({path:'gesture-help-compact-dark.png'});
 await display_size.selectOption('esp-round');await page.locator('.runtime-scene [data-node-id="gesture_help_title"]').waitFor();
 await page.locator('.runtime-scene').screenshot({path:'gesture-help-round-dark.png'});checks++;
 await controls.locator('.chord-key').click();await help_title.waitFor({state:'detached'});
 const bounds=await controls.locator('.key-click').boundingBox();if(!bounds)throw Error('Live Enter key unavailable');await page.mouse.move(bounds.x+bounds.width/2,bounds.y+bounds.height/2);await page.mouse.down();
 await page.locator('.runtime-scene [data-node-id="context_title"]').waitFor();await page.mouse.up();
 await page.locator('.runtime-scene').screenshot({path:'gesture-context-round.png'});checks++;
 const context_title=page.locator('.runtime-scene [data-node-id="context_title"]');await controls.locator('.chord-key').click();await context_title.waitFor({state:'detached'});
 const menu=page.locator('.runtime-scene [data-node-id="screen_context_entries"]');
 const close_menu=page.locator('.runtime-scene [data-node-id="screen_context_close"]');
 const assert_rows=async()=>{await menu.waitFor();check((await menu.locator('[data-item-key]').evaluateAll(nodes=>nodes.map(node=>node.getAttribute('data-item-key')))).join(',')==='home,machine_status','Context menu rows or order changed by input method');};
 const next_group=panel.locator('details').filter({has:page.locator('summary').filter({hasText:'Next'})}).first();
 const next_double=panel.getByLabel('Next double press',{exact:true});
 if(!await next_double.isVisible())await next_group.locator('summary').click();
 const original_next_double=await next_double.inputValue();
 await next_double.selectOption('screen_context_menu');
 await panel.getByText('Button preferences save automatically',{exact:true}).waitFor();
 for(const surface of [{width:390,display:'esp-round'},{width:1440,display:'vga'},{width:390,display:'144p'},{width:1440,display:'esp-round'}]){
  await page.setViewportSize({width:surface.width,height:1000});await display_size.selectOption(surface.display);
  const scene=page.locator('.runtime-scene');
  await scene.click({button:'right'});await assert_rows();await close_menu.click();await menu.waitFor({state:'detached'});
  const box=await scene.boundingBox();if(!box)throw Error('Panel surface is unavailable');
  const point={x:box.x+box.width/2,y:box.y+box.height/2};
  await scene.evaluate((target,{x,y})=>target.dispatchEvent(new PointerEvent('pointerdown',{pointerId:42,pointerType:'touch',clientX:x,clientY:y,bubbles:true,cancelable:true})),point);
  await assert_rows();
  await scene.evaluate((target,{x,y})=>target.dispatchEvent(new PointerEvent('pointerup',{pointerId:42,pointerType:'touch',clientX:x,clientY:y,bubbles:true,cancelable:true})),point);
  await close_menu.click();await menu.waitFor({state:'detached'});
  await controls.locator('.key-next').click({clickCount:2});await assert_rows();
  await scene.screenshot({path:`gesture-screen-context-${surface.display}-${surface.width}.png`});
  await menu.locator('[data-item-key="machine_status"]').click();
  await page.locator('.runtime-scene [data-node-id="machine_status_connection"]').waitFor();
  await page.locator('.runtime-scene [data-node-id="machine_status_close"]').click();
  await menu.waitFor({state:'detached'});
 }
 await next_double.selectOption(original_next_double);
 await panel.getByText('Button preferences save automatically',{exact:true}).waitFor();
 console.log(JSON.stringify({type:'result',suite:'screen_context_live_browser',layouts:4,trigger_paths:3,status:'passed'}));
 await page.emulateMedia({reducedMotion:'reduce'});await page.reload();await page.getByRole('button',{name:'Setup',exact:true}).click();
 await page.getByRole('button',{name:'Load 3D printer demo',exact:true}).click();await wait_for_scene();
 await controls.getByRole('button',{name:'2 buttons',exact:true}).click();await controls.locator('.key-click').click({clickCount:3});
 const demonstration=page.locator('.runtime-scene [data-node-id="gesture_help_demo"]');await demonstration.waitFor();
 const diagram=()=>demonstration.evaluate(element=>{const canvas=element instanceof HTMLCanvasElement?element:element.querySelector('canvas');if(!canvas)throw Error('Missing demonstration canvas');return canvas.toDataURL();});
 const still=await diagram();await page.waitForTimeout(450);check(await diagram()===still,'System reduced-motion preference did not stop the illustrative animation');
 await page.locator('.runtime-scene').screenshot({path:'gesture-help-reduced-motion-round.png'});
 const setup_toggle=page.getByRole('button',{name:'Setup',exact:true});if(await setup_toggle.getAttribute('aria-expanded')!=='true')await setup_toggle.click();const favorites=page.getByRole('region',{name:'Favorites',exact:true});
 await favorites.getByRole('button',{name:'Add screen favorite',exact:true}).click();await favorites.getByText('Favorites save automatically',{exact:true}).waitFor();
 await favorites.getByLabel('Favorite 1 label',{exact:true}).fill('Preparation shortcut');await favorites.getByText('Favorites save automatically',{exact:true}).waitFor();
 await favorites.getByRole('button',{name:'Add macro favorite',exact:true}).click();await favorites.getByText('Favorites save automatically',{exact:true}).waitFor();
 await favorites.getByLabel('Favorite 2 label',{exact:true}).fill('Park macro');await favorites.getByText('Favorites save automatically',{exact:true}).waitFor();
 await favorites.getByLabel('Favorite 2 macro',{exact:true}).fill('park');await favorites.getByText('Favorites save automatically',{exact:true}).waitFor();
 await favorites.getByRole('button',{name:'Move favorite 2 up',exact:true}).click();await favorites.getByText('Favorites save automatically',{exact:true}).waitFor();check(await favorites.getByLabel('Favorite 1 label',{exact:true}).inputValue()==='Park macro','Favorite order did not update');
 await page.reload();await page.getByRole('button',{name:'Setup',exact:true}).click();await favorites.getByLabel('Favorite 1 label',{exact:true}).waitFor();
 check(await favorites.getByLabel('Favorite 1 label',{exact:true}).inputValue()==='Park macro','Favorite order or label lost on reload');check(await favorites.getByLabel('Favorite 1 macro',{exact:true}).inputValue()==='park','Favorite macro target lost on reload');
 await panel.getByLabel('Control scheme',{exact:true}).selectOption('two_button');await panel.locator('summary').filter({hasText:'Next'}).first().click();await panel.getByLabel('Next long press',{exact:true}).waitFor();
 check(await panel.getByLabel('Next long press',{exact:true}).inputValue()==='open_screen'&&await panel.getByLabel('Next long press screen destination',{exact:true}).inputValue()==='temperature.yaml','Saved screen destination did not survive reload');checks++;
 await favorites.getByRole('button',{name:'Remove favorite 1',exact:true}).click();await favorites.getByText('Favorites save automatically',{exact:true}).waitFor();check(await favorites.getByLabel('Favorite 1 label',{exact:true}).inputValue()==='Preparation shortcut','Favorite removal lost the remaining entry');
 await page.getByRole('button',{name:'Load 3D printer demo',exact:true}).click();await wait_for_scene();
 await favorites.getByRole('button',{name:'Open Favorites',exact:true}).click();await page.locator('.runtime-scene [data-node-id="favorites_title"]').waitFor();check((await page.locator('.runtime-scene').innerText()).includes('Preparation shortcut'),'Saved favorite absent from authored screen');
 await page.locator('.runtime-scene').screenshot({path:'gesture-favorites-round.png'});
 await qualify_customization(page,server.url.href,check);
 check(failures.length===0,failures.join('; '));await context.close();console.log(JSON.stringify({type:'result',suite:'gesture_settings_ui',checks,status:'passed',viewports:[1440,390],machine_actuation:false}));
}catch(error){if(page){await page.screenshot({path:'gesture-settings-failure.png',fullPage:true}).catch(()=>undefined);await Bun.write('gesture-settings-failure.html',await page.content()).catch(()=>undefined);}throw error;}finally{await browser.close();server.stop(true);}
