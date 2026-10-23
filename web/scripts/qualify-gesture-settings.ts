import {chromium,type Page} from 'playwright-core';
import {resolve,sep} from 'node:path';
if(!process.env.NI_BUILD_REMOTE_JOB)throw Error('Use isolated ni-build qualification.');
const root=resolve('web/dist');
const server=Bun.serve({hostname:'127.0.0.1',port:0,async fetch(request){const path=resolve(root,'.'+(new URL(request.url).pathname==='/'?'/index.html':new URL(request.url).pathname));if(!path.startsWith(root+sep))return new Response('Forbidden',{status:403});const file=Bun.file(path);return await file.exists()?new Response(file):new Response('Missing',{status:404});}});
const browser=await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,args:['--disable-dev-shm-usage']});
let page:Page|undefined;const failures:string[]=[];let checks=0;
function check(value:boolean,message:string):void{checks++;if(!value)throw Error(message);}
try{
 const context=await browser.newContext({viewport:{width:1440,height:1000}});page=await context.newPage();page.on('pageerror',error=>failures.push(error.message));page.on('request',request=>{if(new URL(request.url()).origin!==server.url.origin)failures.push('Unexpected network request '+request.url());});
 await page.goto(server.url.href);await page.getByRole('button',{name:'Setup',exact:true}).click();const panel=page.getByRole('region',{name:'Special presses'});await panel.getByLabel('Long press (ms)',{exact:true}).waitFor();
 check(await panel.getByLabel('Long press (ms)',{exact:true}).inputValue()==='650','Default long timing');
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
 await page.getByRole('button',{name:'Load 3D printer demo',exact:true}).click();await page.locator('.runtime-scene [data-node-id]').first().waitFor();
 const controls=page.getByRole('complementary',{name:'Simulated panel controls'});await controls.getByRole('button',{name:'2 buttons',exact:true}).click();
 await controls.locator('.key-click').click({clickCount:3});
 await page.locator('.runtime-scene [data-node-id="gesture_help_title"]').waitFor();
 check((await page.locator('.runtime-scene').innerText()).includes('Home'),'Active custom binding absent from live help');
 await page.locator('.runtime-scene').screenshot({path:'gesture-help-round.png'});checks++;
 await page.locator('.runtime-scene [data-node-id="gesture_help_close"]').click();
 const bounds=await controls.locator('.key-click').boundingBox();if(!bounds)throw Error('Live Enter key unavailable');await page.mouse.move(bounds.x+bounds.width/2,bounds.y+bounds.height/2);await page.mouse.down();
 await page.locator('.runtime-scene [data-node-id="context_title"]').waitFor();await page.mouse.up();
 await page.locator('.runtime-scene').screenshot({path:'gesture-context-round.png'});checks++;
 await page.emulateMedia({reducedMotion:'reduce'});await page.reload();await page.getByRole('button',{name:'Setup',exact:true}).click();
 await page.getByRole('button',{name:'Load 3D printer demo',exact:true}).click();await page.locator('.runtime-scene [data-node-id]').first().waitFor();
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
 await favorites.getByRole('button',{name:'Remove favorite 1',exact:true}).click();await favorites.getByText('Favorites save automatically',{exact:true}).waitFor();check(await favorites.getByLabel('Favorite 1 label',{exact:true}).inputValue()==='Preparation shortcut','Favorite removal lost the remaining entry');
 await page.getByRole('button',{name:'Load 3D printer demo',exact:true}).click();await page.locator('.runtime-scene [data-node-id]').first().waitFor();
 await favorites.getByRole('button',{name:'Open Favorites',exact:true}).click();await page.locator('.runtime-scene [data-node-id="favorites_title"]').waitFor();check((await page.locator('.runtime-scene').innerText()).includes('Preparation shortcut'),'Saved favorite absent from authored screen');
 await page.locator('.runtime-scene').screenshot({path:'gesture-favorites-round.png'});
 check(failures.length===0,failures.join('; '));await context.close();console.log(JSON.stringify({type:'result',suite:'gesture_settings_ui',checks,status:'passed',viewports:[1440,390],machine_actuation:false}));
}catch(error){if(page){await page.screenshot({path:'gesture-settings-failure.png',fullPage:true}).catch(()=>undefined);await Bun.write('gesture-settings-failure.html',await page.content()).catch(()=>undefined);}throw error;}finally{await browser.close();server.stop(true);}
