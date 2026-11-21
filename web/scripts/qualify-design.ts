import {chromium} from 'playwright-core';
import {resolve,sep} from 'node:path';
import {decode_screen} from '@smoothie-control/core';
/** Plain-folder listing (plan A9: package.yaml has no `files:`): demo YAML screens plus the shared library as `shared/<rest>`. */
async function demo_yaml_paths():Promise<string[]>{const local=[...new Bun.Glob('*.yaml').scanSync('demos/3d-printer')].filter(path=>path!=='package.yaml'&&path!=='interface.yaml');const shared=[...new Bun.Glob('**/*.yaml').scanSync('examples/shared-screens')].map(path=>'shared/'+path);return [...local,...shared].sort();}
import {COMPONENT_REGISTRY,DEFAULT_LIMITS,type NodeDefinition} from '@smoothie-control/contracts';
/** Manifest members under shared/ come from the shared screen library, as the browser's SD import maps them. */
/** Visible heading: shared-library screens show their `shared_title` node, demo screens show their title. */
const heading=(screen:{title?:string;root:NodeDefinition}):string=>{const find=(node:NodeDefinition):string|undefined=>node.id==='shared_title'?node.text:(node.children??[]).map(find).find(Boolean);return find(screen.root)??screen.title!;};
const demo_file=(path:string):string=>path.startsWith('shared/')?'examples/shared-screens/'+path.slice(7):'demos/3d-printer/'+path;
import {DISPLAY_PRESETS} from '../src/display_presets';
if(!process.env.NI_BUILD_REMOTE_JOB)throw new Error('Use the remote whole-job runner.');
const root=resolve('web/dist');
const server=Bun.serve({hostname:'127.0.0.1',port:18475,async fetch(request){const pathname=decodeURIComponent(new URL(request.url).pathname);const path=resolve(root,'.'+(pathname==='/'?'/index.html':pathname));if(!path.startsWith(root+sep))return new Response('Forbidden',{status:403});const file=Bun.file(path);return await file.exists()?new Response(file):new Response('Missing',{status:404});}});
const browser=await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,env:{...process.env,HOME:'/home/arthur'},args:['--disable-dev-shm-usage']});
let page:import('playwright-core').Page|undefined;let checks=0;const errors:string[]=[];
try{
 const context=await browser.newContext({viewport:{width:1600,height:1100}});page=await context.newPage();page.on('pageerror',error=>errors.push(error.message));
 const view=page;
 const surface=view.locator('.runtime-surface');
 const title=async(value:string):Promise<void>=>{await view.waitForFunction(expected=>[...document.querySelectorAll('.runtime-surface [data-node-id]')].some(node=>node.textContent===expected),value);};
 const click=async(label:string):Promise<void>=>{/* The engine rejects a press while a screen load is pending (navigation_busy): wait for the committed screen first. */await view.waitForFunction(()=>{const s=document.querySelector<HTMLElement>('.runtime-surface');return s?.dataset.lifecycle==='visible'&&s.dataset.pending==='0';},undefined,{timeout:10000}).catch(()=>undefined);await surface.scrollIntoViewIfNeeded();const button=surface.getByRole('button',{name:label,exact:true}).last();await button.waitFor();for(let attempt=0;attempt<8;attempt++){if(await button.evaluate(element=>{const r=element.getBoundingClientRect();return element.contains(document.elementFromPoint(r.x+r.width/2,r.y+r.height/2));})){await button.click();return;}const content=await surface.locator('[data-node-id=n4]').boundingBox();const target=await button.boundingBox();if(!content||!target)throw new Error('Missing control geometry '+label);const old=target.y;const id=await button.getAttribute('data-node-id');await view.mouse.move(content.x+content.width/2,content.y+content.height/2);await view.mouse.wheel(0,target.y+target.height/2-content.y-content.height/2);await view.waitForFunction(({id,old})=>document.querySelector('.runtime-surface [data-node-id="'+id+'"]')?.getBoundingClientRect().y!==old,{id,old});}throw new Error('Control cannot be reached '+label);};
 /** Back to the printer home; shared-library screens have Back instead of Home. Waits on the committed screen, never on a timeout. */
 const settled=():Promise<unknown>=>view.waitForFunction(()=>{const s=document.querySelector<HTMLElement>('.runtime-surface');return s?.dataset.lifecycle==='visible'&&s.dataset.pending==='0';},undefined,{timeout:15000});
 const go_home=async():Promise<void>=>{const heading=():Promise<string|null>=>view.evaluate(()=>document.querySelector('.runtime-surface [data-node-id=n2]')?.textContent??null);for(let step=0;step<8;step++){await settled();const before=await heading();if(before==='Printer status')return;const label=await surface.getByRole('button',{name:'Home',exact:true}).count()>0?'Home':'Back';await click(label);await view.waitForFunction(old=>(document.querySelector('.runtime-surface [data-node-id=n2]')?.textContent??null)!==old,before,{timeout:15000});}throw new Error('go_home did not reach the printer home screen');};
 const graph=new Map<string,{title:string;edges:{label:string;target:string}[]}>();
 for(const file of (await demo_yaml_paths()).map(path=>({path}))){const screen=decode_screen(new Uint8Array(await Bun.file(demo_file(file.path)).arrayBuffer()),DEFAULT_LIMITS,file.path,{registry:COMPONENT_REGISTRY});if(!screen.ok)throw new Error(screen.error.message);const edges:{label:string;target:string}[]=[];function visit(n:NodeDefinition):void{for(const action of n.events?.activate??[])if(action.kind==='navigate')edges.push({label:n.a11y?.label??n.text!,target:action.target});for(const child of n.children??[])visit(child);}visit(screen.value.root);graph.set(file.path,{title:heading(screen.value),edges});}
 const routes=new Map<string,string[]>([['home.yaml',[]]]);/* Edges out of shared-library screens are not followed: their buttons depend on host capabilities the demo lacks. */for(const [path,route] of routes)if(!path.startsWith('shared/'))for(const edge of graph.get(path)!.edges)if(!routes.has(edge.target))routes.set(edge.target,[...route,edge.label]);
 await page.goto('http://127.0.0.1:18475/');await page.getByRole('button',{name:'Printer demo',exact:true}).click();
 // The floating simulated-controls card would cover panel controls on wide presets; collapse it for the geometry checks.
 if(await page.locator('.controls-header').getAttribute('aria-expanded')==='true')await page.locator('.controls-header').click();
 await page.waitForFunction(()=>document.querySelector('.runtime-surface [data-node-id=n2]')?.textContent==='Printer status');
 for(const theme of ['Light','Material','Cyberpunk','Blueprint']){
  await page.getByRole('button',{name:theme,exact:true}).click();
  await page.waitForFunction(label=>[...document.querySelectorAll('.theme-switch button')].some(button=>button.textContent===label&&button.getAttribute('aria-pressed')==='true'),theme);
  // All screen families are exercised in each theme at native round/square,
  // desktop, wide-console and very-short geometries.
  for(const preset of DISPLAY_PRESETS){
   await page.getByLabel('Display size',{exact:true}).selectOption(preset.id);
   await page.waitForFunction(({width,height,shape})=>{const scene=document.querySelector<HTMLElement>('.runtime-scene');return scene?.style.width===width+'px'&&scene.style.height===height+'px'&&scene.dataset.shape===shape;},preset);
   const geometry=await page.locator('.runtime-scene').evaluate(scene=>{
    const r=scene.getBoundingClientRect();const title=scene.querySelector<HTMLElement>('[data-node-id=n2]');const buttons=[...scene.querySelectorAll<HTMLButtonElement>('button')];
    return {width:r.width,height:r.height,title:title?.textContent,buttons:buttons.length,clip:getComputedStyle(scene).clipPath};
   });
   for(const label of ['Print','Prepare','Tune','Settings']){const control=surface.getByRole('button',{name:label,exact:true}).last();if(!await control.evaluate(element=>{const r=element.getBoundingClientRect();return element.contains(document.elementFromPoint(r.x+r.width/2,r.y+r.height/2));}))throw new Error('Home control clipped '+preset.id+' '+label);}
   if(geometry.title!=='Printer status'||geometry.buttons<4)throw new Error('Missing home content '+preset.id);
   if(preset.shape==='round'&&!geometry.clip.startsWith('circle('))throw new Error('Round preview is not clipped');
   if(await page.evaluate(()=>document.documentElement.scrollWidth>window.innerWidth))throw new Error('Host overflow '+preset.id);
   checks++;console.log(JSON.stringify({type:'progress',theme,preset:preset.id,checks}));
   if(['esp-round','esp-square','720p','1080p','wide','144p','vga'].includes(preset.id))await page.screenshot({path:`design-${theme.toLowerCase()}-${preset.id}.png`,fullPage:true});
   if(['esp-round','esp-square','720p','wide','144p'].includes(preset.id)){
    for(const [path,route] of routes){
     await go_home();
     let current='home.yaml';for(const label of route){const edge=graph.get(current)!.edges.find(item=>item.label===label)!;await click(label);await title(graph.get(edge.target)!.title);current=edge.target;}
     await title(graph.get(path)!.title);checks++;
     if(['prepare.yaml','temperature.yaml','printing.yaml','file-details.yaml'].includes(path)&&['esp-round','720p'].includes(preset.id))await page.screenshot({path:`design-${theme.toLowerCase()}-${preset.id}-${path.slice(0,-5)}.png`,fullPage:true});
    }
    await go_home();
   }
  }
 }
 await page.setViewportSize({width:390,height:844});await page.getByLabel('Display size',{exact:true}).selectOption('esp-round');
 await page.waitForFunction(()=>document.querySelector<HTMLElement>('.runtime-scene')?.style.width==='360px');
 if(await page.evaluate(()=>document.documentElement.scrollWidth>390))throw new Error('Narrow host overflow');checks++;
 await page.screenshot({path:'design-narrow-round.png',fullPage:true});
 // A preview resize is presentation, not a new content session. Exercise both
 // committed values and an unfinished edit across remounts with real input.
 await view.setViewportSize({width:1600,height:1100});
 await view.getByLabel('Display size',{exact:true}).selectOption('720p');
 await click('Prepare');await title('Prepare');await click('Temperature');await title('Temperature');
 /* With a control scheme active, Enter opens the on-screen entry editor instead of committing in place; this section exercises the local editors, so use touch and pointer only. */
 await page.locator('.controls-header').click();await page.getByRole('group',{name:'Control scheme'}).getByRole('button',{name:'Off',exact:true}).click();await page.locator('.controls-header').click();
 const nozzle=surface.getByRole('spinbutton',{name:'Nozzle target °C',exact:true});
 /** The field is rebuilt after a resize; wait for the restored value instead of reading it once. */
 const expect_value=async(value:string,message:string):Promise<void>=>{for(let n=0;n<600;n++){if(await nozzle.inputValue().catch(()=>'')===value)return;await view.waitForFunction(()=>new Promise<boolean>(done=>requestAnimationFrame(()=>done(true))));}throw new Error(message);};
 await nozzle.fill('217');await nozzle.press('Enter');
 await view.getByLabel('Display size',{exact:true}).selectOption('esp-round');
 await view.waitForFunction(()=>document.querySelector<HTMLElement>('.runtime-scene')?.style.width==='360px');
 await expect_value('217','Committed edit lost after changing display');checks++;
 await nozzle.fill('219');await view.waitForFunction(()=>new Promise<boolean>(done=>requestAnimationFrame(()=>requestAnimationFrame(()=>done(document.querySelector<HTMLElement>('.runtime-surface')?.dataset.pending==='0')))),undefined,{timeout:15000});
 await view.getByLabel('Display size',{exact:true}).selectOption('esp-square');
 await view.waitForFunction(()=>document.querySelector('.runtime-scene')?.getAttribute('data-shape')==='rect');
 await expect_value('219','Draft edit lost after changing display');checks++;
 await nozzle.press('Enter');await click('Home');await title('Printer status');
 await click('Prepare');await title('Prepare');await click('Preheat material');await title('Preheat');await click('PLA · 200 / 60 °C');await click('Home');await title('Printer status');
 await view.getByLabel('Display size',{exact:true}).selectOption('1080p');
 await surface.getByText('200 °C target',{exact:true}).waitFor();checks++;
 await view.setViewportSize({width:390,height:844});
 await view.waitForFunction(()=>{const scene=document.querySelector<HTMLElement>('.runtime-scene');return scene?.style.width==='1920px'&&scene.getBoundingClientRect().width<390;});
 if(await view.evaluate(()=>document.documentElement.scrollWidth>390))throw new Error('Resizing changed the logical display or overflowed the host');checks++;
 await view.getByRole('button',{name:'100%',exact:true}).click();
 await view.waitForFunction(()=>document.querySelector('.runtime-scene')?.getBoundingClientRect().width===1920);
 const stage=view.getByRole('region',{name:'Display preview',exact:true});
 if(!await stage.evaluate(element=>{element.scrollLeft=element.scrollWidth;return element.scrollLeft>0&&element.scrollWidth>element.clientWidth;}))throw new Error('Actual-size preview cannot scroll horizontally');
 if(await view.evaluate(()=>document.documentElement.scrollWidth>390))throw new Error('Actual-size preview overflowed the page');checks++;
 const permalink=new URL(view.url());if(permalink.searchParams.get('display')!=='1080p'||permalink.searchParams.get('zoom')!=='actual')throw new Error('Preview permalink missing display or zoom');
 await view.reload();
 if(await view.getByLabel('Display size',{exact:true}).inputValue()!=='1080p'||await view.getByRole('button',{name:'100%',exact:true}).getAttribute('aria-pressed')!=='true')throw new Error('Preview permalink did not restore');checks++;
 await view.getByRole('button',{name:'Fit',exact:true}).click();
 await view.getByRole('button',{name:'Printer demo',exact:true}).click();await title('Printer status');
 await view.getByLabel('Display size',{exact:true}).selectOption('esp-round');
 await view.waitForFunction(()=>document.querySelector<HTMLElement>('.runtime-scene')?.style.width==='360px');
 await click('Prepare');await title('Prepare');checks++;
 await view.screenshot({path:'design-narrow-interaction.png',fullPage:true});
 if(errors.length)throw new Error(errors.join('; '));
 console.log(JSON.stringify({type:'summary',checks,result:'passed',themes:4,presets:DISPLAY_PRESETS.length}));await context.close();
}catch(error){if(page&&!page.isClosed()){await Bun.write('design-failure.html',await page.content());await page.screenshot({path:'design-failure.png',fullPage:true});}throw error;}finally{await browser.close();await server.stop(true);}
