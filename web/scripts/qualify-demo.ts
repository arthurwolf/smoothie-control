import { chromium } from 'playwright-core';
import { resolve, sep } from 'node:path';
import { decode_screen } from '@smoothie-control/core';
import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type NodeDefinition } from '@smoothie-control/contracts';
/** Manifest members under shared/ come from the shared screen library, as the browser's SD import maps them. */
/** Visible heading: shared-library screens show their `shared_title` node, demo screens show their title. */
const heading=(screen:{title?:string;root:NodeDefinition}):string=>{const find=(node:NodeDefinition):string|undefined=>node.id==='shared_title'?node.text:(node.children??[]).map(find).find(Boolean);return find(screen.root)??screen.title!;};
const demo_file=(path:string):string=>path.startsWith('shared/')?'examples/shared-screens/'+path.slice(7):'demos/3d-printer/'+path;
if (!process.env.NI_BUILD_REMOTE_JOB) throw new Error('Use ni-build.');
const root = resolve('web/dist');
const server = Bun.serve({hostname:'127.0.0.1',port:18474, async fetch(request) {
 const pathname = decodeURIComponent(new URL(request.url).pathname);
 const path = resolve(root, '.' + (pathname === '/' ? '/index.html' : pathname));
 if (!path.startsWith(root + sep)) return new Response('Forbidden',{status:403});
 const file = Bun.file(path); return await file.exists() ? new Response(file) : new Response('Not found',{status:404});
}});
/** Plain-folder listing (plan A9: package.yaml has no `files:`): demo YAML screens plus the shared library as `shared/<rest>`. */
async function demo_yaml_paths():Promise<string[]>{const local=[...new Bun.Glob('*.yaml').scanSync('demos/3d-printer')].filter(path=>path!=='package.yaml'&&path!=='interface.yaml');const shared=[...new Bun.Glob('**/*.yaml').scanSync('examples/shared-screens')].map(path=>'shared/'+path);return [...local,...shared].sort();}
const screens = new Map<string,{title:string;edges:{label:string;target:string}[]}>();
for (const file of (await demo_yaml_paths()).map(path=>({path}))) {
 const screen = decode_screen(new Uint8Array(await Bun.file(demo_file(file.path)).arrayBuffer()),DEFAULT_LIMITS,file.path,{registry:COMPONENT_REGISTRY});
 if (!screen.ok) throw new Error(JSON.stringify(screen.error));
 const edges:{label:string;target:string}[]=[];
 function visit(node:NodeDefinition):void {
  for (const action of node.events?.activate??[]) if(action.kind==='navigate')edges.push({label:node.text!,target:action.target});
  for(const child of node.children??[])visit(child);
 }
 visit(screen.value.root);screens.set(file.path,{title:heading(screen.value),edges});
}
const routes = new Map<string,string[]>([['home.yaml',[]]]);
/* Edges out of shared-library screens are not followed: their buttons depend on host capabilities the demo lacks. */for(const [path,route] of routes)if(!path.startsWith('shared/'))for(const edge of screens.get(path)!.edges)if(!routes.has(edge.target))routes.set(edge.target,[...route,edge.label]);
const browser = await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,env:{...process.env,HOME:'/home/arthur'},args:['--disable-dev-shm-usage']});
let checks=0;let active_page:import('playwright-core').Page|undefined;
try {
 for(const width of [1440,390]) {
  const context=await browser.newContext({viewport:{width,height:width===390?844:1000}});
  const page=await context.newPage();active_page=page;const errors:string[]=[];page.on('pageerror',error=>errors.push(error.message));page.on('console',message=>{if(message.type()==='error')errors.push('console: '+message.text()+' '+message.location().url);});
  await page.goto('http://127.0.0.1:18474/');
  const surface=page.locator('.runtime-surface');
  const wait_title=async(title:string):Promise<void>=>{await page.waitForFunction(expected=>[...document.querySelectorAll('.runtime-surface [data-node-id]')].some(node=>node.textContent===expected),title);};
  const click_button=async(label:string):Promise<void>=>{
   await surface.scrollIntoViewIfNeeded();
   const button=surface.getByRole('button',{name:label,exact:true});await button.waitFor();
   for(let attempt=0;attempt<8;attempt++){
    const hit=await button.evaluate(element=>{const r=element.getBoundingClientRect();return element.contains(document.elementFromPoint(r.x+r.width/2,r.y+r.height/2));});
    if(hit){await button.click();return;}
    const content=surface.locator('[data-node-id="n4"]');const bounds=await content.boundingBox();const target=await button.boundingBox();
    if(!bounds||!target)throw new Error('Missing scroll geometry '+label);
    const old_top=target.y;const id=await button.getAttribute('data-node-id');
    await page.mouse.move(bounds.x+bounds.width/2,bounds.y+bounds.height/2);
    await page.mouse.wheel(0,(target.y+target.height/2)-(bounds.y+bounds.height/2));
    await page.waitForFunction(({id,old_top})=>document.querySelector('.runtime-surface [data-node-id="'+id+'"]')?.getBoundingClientRect().y!==old_top,{id,old_top});
   }
   throw new Error('Button remains clipped after scrolling: '+label);
  };
  for(const [path,route] of routes) {
   console.log(JSON.stringify({type:'progress',width,path,route}));
   await page.reload();
   await page.getByRole('button',{name:'Printer demo',exact:true}).waitFor();
   await page.getByRole('button',{name:'Printer demo',exact:true}).click();
   await wait_title('Printer status');
   let current_path='home.yaml';
   for(const label of route){const target=screens.get(current_path)!.edges.find(edge=>edge.label===label)!.target;await click_button(label);await wait_title(screens.get(target)!.title);current_path=target;}
   try{await wait_title(screens.get(path)!.title);}catch(error){await Bun.write('demo-failure.html',await page.content());await page.screenshot({path:'demo-failure.png',fullPage:true});throw error;}
   // Shared-library screens (shared/...) are not demo screens: they carry neither the demo warning nor a Home button.
   if(path.startsWith('shared/')){checks++;continue;}
   if(!await surface.getByText('DEMO · No machine commands',{exact:true}).isVisible())throw new Error('Missing demo warning '+path);
   if(await page.evaluate(()=>document.documentElement.scrollWidth>window.innerWidth))throw new Error('Horizontal overflow '+path);
   if(path!=='home.yaml'&&!await surface.getByRole('button',{name:'Home',exact:true}).isVisible())throw new Error('Navigation clipped '+path);
   checks++;
  }
  await page.getByRole('button',{name:'Printer demo',exact:true}).click();
  await click_button('Prepare');
  await click_button('Preheat material');
  await click_button('PLA · 200 / 60 °C');
  await surface.getByText('200',{exact:true}).waitFor();checks++;
  await click_button('Home');
  await click_button('Print');
  await click_button('Benchy · 1 h 25 min');
  await surface.getByText('Benchy',{exact:true}).waitFor();
  await click_button('Start print…');
  await click_button('Start simulated print');
  await click_button('Advance to 50%');
  await page.waitForFunction(()=>document.querySelector('.runtime-surface [role=progressbar]')?.getAttribute('aria-valuenow')==='50');
  await click_button('Pause');
  await click_button('Resume');
  await click_button('Finish demo print');
  await surface.getByText('Print complete',{exact:true}).waitFor();checks++;
  await page.screenshot({path:`demo-${width}.png`,fullPage:true});
  await click_button('Home');
  await click_button('Prepare');
  await click_button('Temperature');
  // The default encoder scheme opens the entry screen overlay (scan mode) instead of editing inline. Walk it like a
  // user: encoder keys move the highlight (a click on the overlay first moves DOM focus off the field so the control
  // scheme captures them), mouse clicks pick a visible group and then a character. Cancel must discard, Done commit.
  const nozzle=surface.getByRole('spinbutton',{name:'Nozzle target °C',exact:true});
  const entry=page.locator('.entry-screen');
  const entry_key=(label:string)=>entry.getByRole('button',{name:label,exact:true});
  const entry_draft=async():Promise<string>=>((await entry.locator('.entry-draft').textContent())??'').replace(/\|$/,'');
  const open_entry=async():Promise<void>=>{await nozzle.focus();await nozzle.press('Enter');await entry.waitFor({state:'visible'});};
  const clear_entry=async():Promise<void>=>{
   await entry.locator('.entry-title').click();
   for(let i=0;i<3;i++)await page.keyboard.press('ArrowUp'); // the groups wrap: 123 -> Cancel -> Done -> Del
   for(let i=0;i<4;i++){await page.keyboard.press('Enter');await page.waitForTimeout(400);} // one more than the three digits already in the field; spaced beyond the 300 ms multi-press window so each is a single press
   for(let i=0;i<3;i++)await page.keyboard.press('ArrowDown'); // back to the first group
   if(await entry_draft()!=='')throw new Error('Entry screen did not clear the draft');
  };
  const type_digits=async(digits:string):Promise<void>=>{
   for(const digit of digits){const group=['123','456','789'].find(list=>list.includes(digit))!;await entry_key(group).click();await entry_key(digit).click();}
  };
  await open_entry();
  await clear_entry();
  await type_digits('281');
  if(await entry_draft()!=='281')throw new Error('Entry screen draft is wrong');checks++;
  await entry_key('Cancel').click();await entry.waitFor({state:'hidden'});
  if(await nozzle.inputValue()!=='200')throw new Error('Cancel did not discard the draft');checks++;
  await open_entry();
  await clear_entry();
  await type_digits('215');
  await entry_key('Done').click();await entry.waitFor({state:'hidden'});
  if(await nozzle.inputValue()!=='215')throw new Error('Numeric entry screen failed');checks++;
  await click_button('Back');
  await wait_title('Prepare');checks++;
  for(let i=0;i<35;i++){await click_button('Move axes');await wait_title('Move axes');await click_button('Back');await wait_title('Prepare');}
  await wait_title('Prepare');checks++;
  await click_button('Home');
  await page.screenshot({path:`demo-home-${width}.png`,fullPage:true});
  await page.reload();await page.getByRole('button',{name:'Setup',exact:true}).click();await page.getByRole('button',{name:'Select stored interface',exact:true}).click();
  await wait_title('Printer status');checks++;
  if(errors.length)throw new Error(errors.join('; '));
  await context.close();
 }
 console.log(JSON.stringify({type:'summary',screens:screens.size,checks,result:'passed',widths:[1440,390]}));
}catch(error){if(active_page&&!active_page.isClosed()){await Bun.write('demo-failure.html',await active_page.content());await active_page.screenshot({path:'demo-failure.png',fullPage:true});}throw error;}finally{await browser.close();await server.stop(true);}
